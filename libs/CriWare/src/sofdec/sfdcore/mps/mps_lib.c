#include <harness_catalog.h>
extern const char MPSLIB_version_str[];
__attribute__((aligned(4))) u32 sMpsVersionString; // name-guess: MPS_Init stores the CRI MPS version string address (.rodata:0x8051C488) here; no other TU xrefs
__attribute__((aligned(4))) u32 sMpsWorkBase[1]; // name-guess: work-buffer base pointer written by MPS_Init and reloaded by the MPS handle/error routines
__attribute__((aligned(4))) u32 sMpsLastHandle[2]; // name-guess: handle cached by MPSLIB_CheckHn and the MPS_Finish error path; retail size 0x8


extern int UTY_MemsetDword(u32 *, u32, int);
extern void MPSDEC_Init(void);
extern void MPSGET_Init(void);
extern void MPSDEC_Finish(void);
extern void MPSGET_Finish(void);
extern int MPSDEC_DecHdMpeg1(void);

void *mpslib_InitHn(u32 *entry);


/* MPS global state:
 *   sMpsVersionString: default error handler (set by MPS_Init)
 *   sMpsWorkBase[0]: work buffer pointer
 *   sMpsLastHandle[0]: last validated handle
 * Work buffer layout:
 *   +0x00: error callback
 *   +0x04: error callback arg
 *   +0x08: global error code
 *   +0x0C: max streams
 *   +0x10: stream entries[0..max-1] (each 0x130 bytes)
 */

#define MPS_ENTRY_SIZE 0x130

/* One stream entry inside the work buffer (0x130 bytes) */
typedef struct {
    u32 field_0x00; /* 0x00: state (1 = free) */
    u8  pad[0x12C];
} MPS_STREAM;

typedef struct {
    void (*errCb)(u32, u32); /* 0x00 */
    u32 errArg;              /* 0x04 */
    u32 errCode;             /* 0x08 */
    s32 maxStreams;          /* 0x0C */
    MPS_STREAM streams[1];   /* 0x10 */
} MPS_WORK;

int MPS_Init(int max_streams, void *work_buf) {
    int i;
    MPS_STREAM *streams;
    u32 magic;

    /* endianness check: first byte of 0x01020304 must be 0x01 (big-endian);
     * the default-handler store is scheduled below the check */
    sMpsVersionString = (u32)MPSLIB_version_str;
    magic = 0x01020304;
    if (((u8 *)&magic)[0] != 1) {
        for (;;) ((void (*)(void))-1)();
    }

    sMpsWorkBase[0] = (u32)work_buf;

    /* Clear the work buffer: (max_streams - 1) * 0x130 + 0x140 bytes */
    UTY_MemsetDword((u32 *)work_buf, 0,
                    (u32)((max_streams - 1) * MPS_ENTRY_SIZE + 0x140) / 4);

    /* Initialize work buffer header. */
    {
        MPS_WORK *w = (MPS_WORK *)sMpsWorkBase[0];
        w->errCb = NULL;
        w->errArg = 0;
        w->errCode = 0;
        w->maxStreams = max_streams;
        streams = w->streams;
    }
    for (i = 0; i < max_streams; i++, streams++) {
        streams->field_0x00 = 1;
    }

    MPSDEC_Init();
    MPSGET_Init();
    return 0;
}

void MPS_Finish(void) {
    u8 *entry = (u8 *)sMpsWorkBase[0] + 0x10;
    int i = 0;
    int count = ((u32 *)sMpsWorkBase[0])[3];

    for (; i < count; entry += MPS_ENTRY_SIZE, i++) {
        u32 *cur = (u32 *)entry;
        u32 err;

        /* Skip free entries (state == 1) */
        if (((s32 *)cur)[0] == 1) continue;

        /* Validate entry */
        if (cur == NULL) {
            err = (u32)-1;
        } else if (((s32 *)cur)[0] == 1) {
            err = (u32)-1;
        } else {
            sMpsLastHandle[0] = (u32)cur;
            err = 0;
        }

        if (err != 0) {
            u32 *gbase = (u32 *)sMpsWorkBase[0];
            gbase[2] = 0xFF020103;
            if (gbase[0]) {
                ((void (*)(u32, u32))gbase[0])(gbase[1], 0xFF020103);
            }
        } else {
            cur[0] = 1;
        }
    }

    MPSDEC_Finish();
    MPSGET_Finish();
}

int MPSLIB_SetErr(void *handle, u32 err_code) {
    if (handle == NULL) {
        u32 *base = (u32 *)sMpsWorkBase[0];
        base[2] = err_code;
        if (err_code && base[0]) {
            ((void (*)(u32, u32))base[0])(base[1], err_code);
        }
    } else {
        ((u32 *)handle)[3] = err_code;
        if (err_code) {
            u32 *hb = (u32 *)handle;
            if (hb[1]) {
                ((void (*)(u32, u32))hb[1])(hb[2], err_code);
            }
        }
    }
    return err_code;
}

int MPS_GetErrInf(void *handle, void *cb, void *arg) {
    if (handle == NULL) {
        u32 *base = (u32 *)sMpsWorkBase[0];
        base[0] = (u32)cb;
        base[1] = (u32)arg;
    } else {
        int err = 0;

        if (handle == NULL) {
            err = -1;
        } else if (((s32 *)handle)[0] == 1) {
            err = -1;
        } else {
            sMpsLastHandle[0] = (u32)handle;
            err = 0;
        }

        if (err) {
            u32 *base = (u32 *)sMpsWorkBase[0];
            base[2] = 0xFF020101;
            if (base[0]) {
                ((void (*)(u32, u32))base[0])(base[1], 0xFF020101);
            }
            return 0xFF020101;
        }

        ((u32 *)handle)[1] = (u32)cb;
        ((u32 *)handle)[2] = (u32)arg;
    }
    return 0;
}

int MPSLIB_CheckHn(void *handle) {
    if (handle == NULL) return -1;
    if (((s32 *)handle)[0] == 1) return -1;
    sMpsLastHandle[0] = (u32)handle;
    return 0;
}

// Scan the MPS entry table for a free slot (type == 1). Kept as a same-TU
// helper that MWCC inlines so the match loop emits the retail's
// branch-over-branch shape (`bne continue; b found`); the direct goto form
// folds to a single `beq` (MWCC_CASES: btm_bda_to_acl pattern).
static __inline u32 *mps_find_free(u32 *base, int count) {
    u32 *entry;
    int i;
    for (i = 0, entry = base + 4; i < count; i++, entry += MPS_ENTRY_SIZE / 4) {
        if (((s32 *)entry)[0] == 1) {
            return entry;
        }
    }
    return 0;
}

void *MPS_Create(void) {
    u32 *base = (u32 *)sMpsWorkBase[0];
    int count = base[3];
    u32 *entry = mps_find_free(base, count);
    if (entry == NULL) {
        return NULL;
    }
    return mpslib_InitHn(entry);
}

void *mpslib_InitHn(u32 *entry) {
    int i;

    UTY_MemsetDword(entry, 0, 0x4C);

    entry[0] = 2;     /* +0x00: state = active */
    entry[1] = 0;     /* +0x04: callback = NULL */
    entry[2] = 0;     /* +0x08: callback arg = NULL */
    entry[3] = 0;     /* +0x0C: error code = 0 */
    entry[4] = 2;     /* +0x10: type = 2 */

    /* +0x18: s64 = -1LL (stored lo then hi on big-endian PPC) */
    entry[6] = 0xFFFFFFFF;
    entry[7] = 0xFFFFFFFF;
    /* +0x20..+0xA4: s32 fields = -1 */
    for (i = 8; i <= 41; i++) {
        entry[i] = (u32)-1;
    }
    /* +0xA8, +0xB0: two s64 fields = -1LL */
    entry[42] = 0xFFFFFFFF;
    entry[43] = 0xFFFFFFFF;
    entry[44] = 0xFFFFFFFF;
    entry[45] = 0xFFFFFFFF;
    /* +0xB8..+0xCC: s32 fields = -1 */
    for (i = 46; i <= 51; i++) {
        entry[i] = (u32)-1;
    }

    entry[52] = 0;                       /* +0xD0 */
    entry[53] = (u32)MPSDEC_DecHdMpeg1;  /* +0xD4: dec_hd function */

    /* Clear +0xD8..+0xFC */
    for (i = 54; i <= 63; i++) {
        entry[i] = 0;
    }

    return entry;
}

int MPS_Destroy(void *handle) {
    u32 err;

    if (handle == NULL) {
        err = (u32)-1;
    } else if (((s32 *)handle)[0] == 1) {
        err = (u32)-1;
    } else {
        sMpsLastHandle[0] = (u32)handle;
        err = 0;
    }

    if (err) {
        u32 *base = (u32 *)sMpsWorkBase[0];
        base[2] = 0xFF020103;
        if (base[0]) {
            ((void (*)(u32, u32))base[0])(base[1], 0xFF020103);
        }
        return 0xFF020103;
    }

    ((u32 *)handle)[0] = 1;
    return 0;
}

const char MPSLIB_version_str[] = "\nCRI MPS/WII Ver.2.067 Build:Oct 28 2009 11:37:53\n\0Append: MW4302 WII30Jul2008Patch04\n";

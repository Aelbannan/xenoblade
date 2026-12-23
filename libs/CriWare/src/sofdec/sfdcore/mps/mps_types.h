#pragma once

#include <types.h>

/*
 * Internal work layouts of the MPS (MPEG program stream) demuxer, as seen by
 * the mps_* modules of sfdcore.  An MPS entry handed out by MPS_Create()
 * (mps_lib) is one of these blocks: the error-handler hook plus the header
 * slots the decoders fill in place (mpsdec_DecPackHd / DecSysHd / DecPketHd)
 * and the callbacks MPS_Set*Fn installs.
 *
 * The header slots are what the public MPS_Get*Hd accessors (mps_get) copy
 * back out, so every offset below doubles as the source of those getters'
 * displacement.  Fields whose meaning is still unknown keep the
 * `field_0x....` spelling with their offset recorded.
 */

struct MPS_WORK;

/* Decodes the headers at buf: used gets their size, flag what was found */
typedef s32 (*mps_dechd_fn)(struct MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *flag);

/* One stream named by a system header */
typedef struct MPS_DESC {
    u8  stream_id;
    u8  flag;
    u16 size;
} MPS_DESC;

/* System header as the MPS_SetSystemFn() callback gets it */
typedef struct MPS_SYS_CB {
    u32      rate;       /* 0x00 mux rate (sys.w1) */
    u8       b0;         /* 0x04 sys.w2 */
    u8       b1;         /* 0x05 sys.w4 */
    u8       b2;         /* 0x06 sys.w5 */
    u8       b3;         /* 0x07 sys.w6 */
    u8       b4;         /* 0x08 sys.w7 */
    u8       b5;         /* 0x09 sys.w3 */
    u8       b6;         /* 0x0A (ext >> 24) & 1 */
    u8       b7;         /* 0x0B ext & 0x7F */
    u32      count;      /* 0x0C */
    MPS_DESC descs[50];  /* 0x10 */
} MPS_SYS_CB;

typedef void (*mps_sys_fn)(void *obj, MPS_SYS_CB *sys);
typedef void (*mps_pes_fn)(void *obj, u8 stream_id, s64 pts);
typedef void (*mps_err_fn)(void *obj, s32 err);

/* MPS pack header, decoded by mpsdec_DecPackHd (work + 0x18) */
typedef struct MPS_PACKHD {
    union {
        u64 scr;
        struct {
            u32 scr_h;   /* 0x18: SCR bits [31:15] (2 + 15 bits) */
            u32 scr_l;   /* 0x1C: SCR low 15 bits */
        };
    };
    u32 flag;    /* 0x20: set when the 2-bit marker is zero */
    s32 rate;    /* 0x24: 22-bit mux rate */
} MPS_PACKHD;

/* MPS system header, decoded by mpsdec_DecSysHd (work + 0x28) */
typedef struct MPS_SYSHDR {
    s32 w0; /* 0x28 */
    s32 w1; /* 0x2C */
    s32 w2; /* 0x30 */
    s32 w3; /* 0x34 */
    s32 w4; /* 0x38 */
    s32 w5; /* 0x3C */
    s32 w6; /* 0x40 */
    s32 w7; /* 0x44 */
} MPS_SYSHDR;

/* MPS packet header, decoded by mpsdec_DecPketHd (work + 0xA8) */
typedef struct MPS_PKETHD {
    union {
        s64 pts;
        struct {
            u32 pts_lo;     /* 0xA8 */
            u32 pts_hi;     /* 0xAC */
        };
    };
    union {
        s64 dts;
        struct {
            u32 dts_lo;     /* 0xB0 */
            u32 dts_hi;     /* 0xB4 */
        };
    };
    u32 stream_id;  /* 0xB8 */
    u32 type;       /* 0xBC */
    u32 sub;        /* 0xC0 */
    u32 length;     /* 0xC4 */
    u32 mpeg1_pts;  /* 0xC8 */
    s32 payload;    /* 0xCC */
} MPS_PKETHD;

/* Error callback and the last error */
typedef struct MPS_ERRINF {
    mps_err_fn fn;               /* 0x00 */
    void      *obj;              /* 0x04 */
    s32        err;              /* 0x08 */
} MPS_ERRINF;

/* MPS_WORK.stat */
#define MPS_STAT_FREE 1
#define MPS_STAT_USED 2

typedef struct MPS_WORK {
    s32        stat;             /* 0x00 MPS_STAT_* */
    MPS_ERRINF err;              /* 0x04 */
    u32        field_0x10;       /* 0x10 packet-header stream count */
    u8         field_0x14[0x04]; /* 0x14 */
    MPS_PACKHD  pack;             /* 0x18 pack header */
    MPS_SYSHDR   sys;              /* 0x28 current system header */
    MPS_SYSHDR   sys_save[3];      /* 0x48 per-stream saved copies */
    MPS_PKETHD  pket;             /* 0xA8 packet header */
    s32        field_0xd0;       /* 0xD0 */
    mps_dechd_fn dec_fn;         /* 0xD4 MPS_DecHd callback */
    s32        field_0xd8[3];    /* 0xD8 */
    mps_sys_fn sys_fn;           /* 0xE4 MPS_SetSystemFn hook */
    void      *sys_obj;          /* 0xE8 */
    void      *psmap_fn;         /* 0xEC MPS_SetPsMapFn hook */
    void      *psmap_obj;        /* 0xF0 */
    mps_pes_fn pes_fn;           /* 0xF4 MPS_SetPesFn hook */
    void      *pes_obj;          /* 0xF8 */
    s32        field_0xfc;       /* 0xFC */
    u8         field_0x100[0x30]; /* 0x100 */
} MPS_WORK;                       /* 0x130 */

/* Work of the library: handed to MPS_Init, which sizes it for the number of
 * handles the caller asks for. */
typedef struct MPS_LIBWORK {
    MPS_ERRINF err;              /* 0x00 errors not tied to a handle */
    s32        numHn;            /* 0x0C */
    MPS_WORK   hn[1];            /* 0x10 numHn handles */
} MPS_LIBWORK;
#define MPS_WORK_SIZE(num) (sizeof(MPS_LIBWORK) + ((num) - 1) * sizeof(MPS_WORK))

/* mps_lib.c; functions returning s32 return 0 or an error code */
s32 MPS_Init(s32 num, MPS_LIBWORK *work);
void MPS_Finish(void);
MPS_WORK *MPS_Create(void);
s32 MPS_Destroy(MPS_WORK *hn);
s32 MPS_GetErrInf(MPS_WORK *hn, mps_err_fn fn, void *obj); /* installs the callback */
s32 MPSLIB_CheckHn(MPS_WORK *hn);
s32 MPSLIB_SetErr(MPS_WORK *hn, s32 err);

/* mps_dec.c */
void MPSDEC_Init(void);
void MPSDEC_Finish(void);
void MPS_SetSystemFn(MPS_WORK *hn, mps_sys_fn fn, void *obj);
void MPS_SetPsMapFn(MPS_WORK *hn, void *fn, void *obj);
void MPS_SetPesFn(MPS_WORK *hn, mps_pes_fn fn, void *obj);
s32 MPS_DecHd(MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *flag);
s32 MPSDEC_DecHdMpeg1(MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *flag);

/* mps_del.c */
s32 MPS_CheckDelim(const u8 *buf);

/* mps_get.c */
void MPSGET_Init(void);
void MPSGET_Finish(void);
s32 MPS_GetPackHd(MPS_WORK *hn, MPS_PACKHD *hd);
s32 MPS_GetSysHd(MPS_WORK *hn, MPS_SYSHDR *hd, s32 idx);
s32 MPS_GetLastSysHd(MPS_WORK *hn, MPS_SYSHDR *hd);
s32 MPS_GetPketHd(MPS_WORK *hn, MPS_PKETHD *hd);

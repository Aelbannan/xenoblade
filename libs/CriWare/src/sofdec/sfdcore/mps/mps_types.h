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

/* Decodes the headers at buf: used gets their size, out_delim what was found */
typedef s32 (*mps_dechd_fn)(struct MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *out_delim);

/* One stream named by a system header */
typedef struct MPS_DESC {
    u8  stream_id;
    u8  buf_scale;
    u16 buf_size;
} MPS_DESC;

/* System header as the MPS_SetSystemFn() callback gets it */
typedef struct MPS_SYS_CB {
    u32      rate;              /* 0x00 mux rate bound */
    u8       audio_bound;       /* 0x04 number of audio streams */
    u8       fixed_flag;        /* 0x05 fixed bitrate */
    u8       csps_flag;         /* 0x06 constrained system parameters */
    u8       audio_lock;        /* 0x07 audio sampling locked to the system clock */
    u8       video_lock;        /* 0x08 picture rate locked to the system clock */
    u8       video_bound;       /* 0x09 number of video streams */
    u8       rate_restriction;  /* 0x0A (ext >> 24) & 1 */
    u8       reserved;          /* 0x0B ext & 0x7F */
    u32      num_desc;          /* 0x0C entries used in descs */
    MPS_DESC descs[50];         /* 0x10 */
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
    u32 mpeg1;   /* 0x20 the 2-bit marker of MPEG-2 is zero */
    s32 rate;    /* 0x24: 22-bit mux rate */
} MPS_PACKHD;

/* MPS system header, decoded by mpsdec_DecSysHd (work + 0x28) */
typedef struct MPS_SYSHDR {
    s32 hdr_len;     /* 0x28 bytes behind the length field */
    s32 rate_bound;  /* 0x2C mux rate bound */
    s32 audio_bound; /* 0x30 number of audio streams */
    s32 video_bound; /* 0x34 number of video streams */
    s32 fixed_flag;  /* 0x38 fixed bitrate */
    s32 csps_flag;   /* 0x3C constrained system parameters */
    s32 audio_lock;  /* 0x40 audio sampling locked to the system clock */
    s32 video_lock;  /* 0x44 picture rate locked to the system clock */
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
    u32 std_buf_size; /* 0xC8 P-STD buffer size in bytes */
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
    u32        len_bytes;        /* 0x10 bytes of the length field in a packet header, 2 or 4 */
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
s32 MPS_DecHd(MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *out_delim);
s32 MPSDEC_DecHdMpeg1(MPS_WORK *hn, u8 *buf, s32 size, s32 *used, s32 *out_delim);

/* mps_del.c */
s32 MPS_CheckDelim(const u8 *buf);

/* mps_get.c */
void MPSGET_Init(void);
void MPSGET_Finish(void);
s32 MPS_GetPackHd(MPS_WORK *hn, MPS_PACKHD *hd);
s32 MPS_GetSysHd(MPS_WORK *hn, MPS_SYSHDR *hd, s32 idx);
s32 MPS_GetLastSysHd(MPS_WORK *hn, MPS_SYSHDR *hd);
s32 MPS_GetPketHd(MPS_WORK *hn, MPS_PKETHD *hd);

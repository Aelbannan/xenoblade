#ifndef CRIWARE_SOFDEC_MPV_TYPES_H
#define CRIWARE_SOFDEC_MPV_TYPES_H

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* ------------------------------------------------------------------------- */
/* Module work area                                                          */
/* ------------------------------------------------------------------------- */

/* The 0x60-byte MPV configuration block MPV_Init() fills in and every handle
 * copies at creation time (the copy lives at handle+0xB10, 0x40 bytes of the
 * 0x60 -- the last 0x20 bytes are the per-handle clip table pointer set).
 * Retail references this block through its own symbol, so it is a type of its
 * own and also embedded in MpvWork below. */
typedef struct MpvCfg {
    u8  _pad0x00[0x48];     /* 0x00 */
    u32 flushSw;            /* 0x48 non-zero = cache-flush the work blocks */
    u32 hnBase;             /* 0x4c handle block base */
    u32 vlcBase;            /* 0x50 VLC/decode block base */
    s32 hnNum;              /* 0x54 number of handler blocks */
    u32 memBase;            /* 0x58 aligned work-area base */
    u8  _pad0x5c[0x04];     /* 0x5c */
} MpvCfg;                   /* 0x60 */

/* The module work area starts at 0x80602B80: an 8-byte header, then the
 * configuration block, then the 0x400-byte clip table mpvlib_InitClip0255()
 * seeds.  MPV_Init() addresses all three through this one symbol. */
typedef struct MpvWork {
    u32 field_0x00;         /* 0x00 */
    u32 verPtr;             /* 0x04 version string pointer */
    MpvCfg cfg;             /* 0x08 configuration block (own symbol too) */
    u8  clipTbl[0x400];     /* 0x68 clip table (lbl_eu_80602BE8) */
    u32 clipBuf;            /* 0x468 clip working copy inside the VLC block */
} MpvWork;

/* ------------------------------------------------------------------------- */
/* Decoder handle                                                            */
/* ------------------------------------------------------------------------- */

/* One MPV decoder handle.  MPV_Init() hands the module a work area that is
 * carved into 0xDC0-byte blocks, one per stream; every block starts with
 * state == 1 (free) and MPV_Create() flips it to 2 (in use).  The picture
 * attribute and error records are the shared Sofdec ones because both are
 * handed to the application verbatim. */
#define MPV_HN_SIZE      0x0DC0
#define MPV_HN_STATE_FREE 1
#define MPV_HN_STATE_USED 2

/* One motion-compensation output-row descriptor: a plane base and its stride. */
typedef struct MpvMcRow {
    s32 base;               /* +0x0 plane base address */
    s32 stride;             /* +0x4 row stride */
} MpvMcRow;                 /* 0x8 */

// name-guess: one motion-compensation output descriptor.  Retail's mpv_umc code
// takes the address of the whole descriptor at handle+0xaa0, count included.
typedef struct MpvMcOi {
    s32 ccnt;               /* +0x0 output row count */
    MpvMcRow rows[6];       /* +0x4 output blocks: [0..1] chroma, [2..5] luma */
} MpvMcOi;                  /* 0x34 */

// name-guess: plane0/plane1 are the two base pointers read by mpvumc_OneReadMb.
typedef struct MpvFrameBases {
    u8* plane0;             /* +0x0 luma base */
    u32 word4;              /* +0x4 opaque word between the two bases */
    u8* plane1;             /* +0x8 chroma base */
} MpvFrameBases;            /* 0xc */

typedef struct MpvFrameSub {
    MpvFrameBases bases;    /* +0x0 */
    s16 stride;             /* +0xc */
    s16 chromaStride;       /* +0xe */
} MpvFrameSub;              /* 0x10 */

/* Motion-vector pair.  Field names follow mpv_dec.c's c90[4]/ca0/ca4/ca8/cac
 * block at 0xc90; the backward copy at 0xcb4 has the same shape. */
typedef struct MpvMvPair {
    s32 c90[4];             /* +0x00 */
    s32 ca0;                /* +0x10 */
    s32 ca4;                /* +0x14 */
    s32 ca8;                /* +0x18 */
    s32 cac;                /* +0x1c */
} MpvMvPair;                /* 0x20 */

// name-guess: MC kernel working set held at handle+0xa90.
typedef struct MpvMcWork {
    u8* tbl;                /* +0x0 quantiser table */
    s16* idx;               /* +0x4 MC index table */
    u8* src;                /* +0x8 ref 0 plane */
    u8* src2;               /* +0xc ref 1 plane */
} MpvMcWork;                /* 0x10 */

// name-guess: per-macroblock descriptor at handle+0x9c4, filled by the two
// mpvcdec_IntraBlocksInt1 variants and consumed by their DCT callbacks.
typedef struct MpvIntraBlock {
    u8  _pad0x00[0x1c];     /* +0x00 */
    u32 ref;                /* +0x1c */
    u32 work;               /* +0x20 */
    u32 quant;              /* +0x24 */
    u32 src;                /* +0x28 */
    void* dcSizTbl;         /* +0x2c DC size table (MPVABDEC_BLK::dctbl) */
    u32 flag;               /* +0x30 */
} MpvIntraBlock;            /* 0x34 */

// name-guess: u32-returning intra-block callback used by the two MPVCDEC
// intra decoders; the retail table at handle+0xd3c stores both entry points.
typedef u32 (*MpvIntraFn)(void*, void*);

typedef struct MpvHn {
    // name-guess: DCT/intra work regions addressed by the MPVCDEC decoders.
    u32 intraWork[0xC0];    /* 0x000..0x2ff */
    u32 intraWorkB[0x10];   /* 0x300..0x33f */
    u32 nintraWork;         /* 0x340 */
    u8  _pad0x344[0x3c];    /* 0x344..0x37f */
    u8  mcWork[0x600];      /* 0x380 motion-compensation work area */
    u32 bitsHi;             /* 0x980 bit accumulator, high word */
    u32 bitsLo;             /* 0x984 bit accumulator, low word */
    s32 bitCnt;             /* 0x988 bit count in the accumulator */
    u8* bitPtr;             /* 0x98c word cursor of the coded stream */
    u32 vlcTbl[7];          /* 0x990 copied-in code-table addresses */
    u8  _pad0x9ac[0x04];    /* 0x9ac */
    u32 vlcBufA;            /* 0x9b0 VLC block + 0x1100 */
    // name-guess: DCT-block base published by MPVCDEC_StartFrame.
    u32 dctBlockBase;       /* 0x9b4 */
    u32 vlcBufB;            /* 0x9b8 VLC block + 0x11e0 */
    u32 vlcBufC;            /* 0x9bc VLC block + 0x1200 */
    u8* clipTbl;            /* 0x9c0 clip table (0x180 = unity entry) */
    MpvIntraBlock intraBlk; /* 0x9c4..0x9f7 */
    u8  _pad0x9f8[0xa10 - 0x9f8];
    u32 dctCntFwd;          /* 0xa10 forward DCT count (MPV_GetDctCnt) */
    u32 dctCntBwd;          /* 0xa14 backward DCT count */
    u8  _pad0xa18[0xa4c - 0xa18];
    // name-guess: MC kernel parameter block written by MPVMC08/16_Init.
    s32 mcParams[0x11];     /* 0xa4c */
    MpvMcWork mcKernel;     /* 0xa90 MC kernel working set */
    MpvMcOi mcOiRt;         /* 0xaa0 output descriptor for the output frame */
    MpvMcOi mcOiTa;         /* 0xad4 output descriptor for the MC work area */
    s32 state;              /* 0xb08 MPV_HN_STATE_* */
    u32 field_0xb0c;        /* 0xb0c */
    u32 cfgImg[0x10];       /* 0xb10 64-byte copy of the MpvCfg block */
    u32 mbVal;              /* 0xb50 value reloaded into 0xd48 by the decoder */
    void (*mbCb)(void*);    /* 0xb54 macroblock callback */
    void* mbCtx;            /* 0xb58 its context */
    SfdMpvPicAtr picAtr;    /* 0xb5c attributes of the current picture */
    u8  errInfo[0xbf0 - 0xBDC]; /* 0xbdc MPVERR error record prefix */
    MpvFrameSub refSub;     /* 0xbf0 reference frame descriptors */
    MpvFrameSub outFrame;   /* 0xc00 output frame descriptors */
    // name-guess: output-frame/MC fields at 0xc10..0xcf0 (InitOutRfb + skip handlers).
    u32 outRfb0;            /* 0xc10 */
    u32 outRfb1;            /* 0xc14 */
    u32 outRfb2;            /* 0xc18 */
    s16 outRfbWidth;        /* 0xc1c */
    s16 outRfbHeight;       /* 0xc1e */
    u32 outRfb3;            /* 0xc20 */
    u8  errInfoTailC24[0xc34 - 0xc24]; /* 0xc24 MPVERR error tail */
    u32 outT0;              /* 0xc34 */
    u32 outT1;              /* 0xc38 */
    u32 outT2;              /* 0xc3c */
    s16 outT3;              /* 0xc40 */
    s16 outT4;              /* 0xc42 */
    u8  errInfoTailC44[0xc64 - 0xc44]; /* 0xc44 MPVERR error tail */
    void (*c64)(void*);     /* 0xc64 */
    void (*c68)(void*);     /* 0xc68 */
    void (*c6c)(void*);     /* 0xc6c */
    void (*c70)(void*);     /* 0xc70 */
    void (*skipMbCb)(struct MpvHn*); /* 0xc74 skipped-MB dispatcher */
    u8  errInfoTailC78[0xc84 - 0xc78]; /* 0xc78 MPVERR error tail */
    // name-guess: DCT transform callback installed by MPVCDEC_StartFrame.
    void (*dctTransFn)(void*, s32); /* 0xc84 */
    u8  errInfoTailC88[0xc8c - 0xc88]; /* 0xc88 MPVERR error tail */
    // name-guess: quantiser selector copied into the intra-block descriptor.
    u32 intraQuant;         /* 0xc8c */
    MpvMvPair fwdMv;        /* 0xc90 forward motion params */
    u8  padCB0[0xcb4 - 0xcb0]; /* 0xcb0 gap before the backward pair */
    MpvMvPair backMv;       /* 0xcb4 backward motion params */
    u8  padCD4[0xcd8 - 0xcd4]; /* 0xcd4 final gap before the MB counter */
    s32 mbIndex;            /* 0xcd8 */
    s32 mbColumn;           /* 0xcdc */
    s32 mbRow;              /* 0xce0 */
    u8  padCE4[0xcec - 0xce4]; /* 0xce4 */
    s32 mcMode;             /* 0xcec */
    // name-guess: intra-block source pointers at 0xcf0/4/8.
    u32 intraSrc[3];        /* 0xcf0..0xcf8 */
    // name-guess: MPV_DecodeFrmSj/MPV_RequestStop compare this with 2 (MPEG2 video).
    s32 codecMode;          /* 0xcfc codec selector */
    s32 field_0xd00;        /* 0xd00 8 = block functions stay as they are */
    u8  _pad0xd04[0xD0C - 0xd04];
    u8* plane[6];           /* 0xd0c reference plane pointers handed to MC */
    u8  _pad0xd24[0xD38 - 0xd24];
    u32 field_0xd38;        /* 0xd38 */
    // name-guess: intra/non-intra decode callbacks and their quantiser params.
    MpvIntraFn intraFn;     /* 0xd3c */
    MpvIntraFn nintraFn;    /* 0xd40 */
    u32 field_0xd44;        /* 0xd44 */
    u8  _pad0xd48[4];       /* 0xd48 */
    void* dcSizTblY;        /* 0xd4c DC size table of luminance blocks */
    void* dcSizTblC;        /* 0xd50 DC size table of chrominance blocks */
    void* m2v;              /* 0xd54 motion-vector helper (MPVM2V_Create) */
    u8  _pad0xd58[0xDA8 - 0xd58];
    // name-guess: MPV_RequestStop sets this to 1 to request decoder shutdown.
    u32 stopRequest;        /* 0xda8 stop flag */
    u8  _pad0xdac[MPV_HN_SIZE - 0xdac];
} MpvHn;                    /* 0xDC0 */

#endif

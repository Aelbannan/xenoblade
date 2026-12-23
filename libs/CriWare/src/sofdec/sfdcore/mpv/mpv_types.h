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

/* Decoder handle as the callers of the MPV_* functions see it; inside the
 * decoder it is an MpvHn */
typedef struct MPV_OBJ* MPV;

/* One MPV decoder handle.  MPV_Init() hands the module a work area that is
 * carved into 0xDC0-byte blocks, one per stream; every block starts with
 * state == 1 (free) and MPV_Create() flips it to 2 (in use).  The picture
 * attribute and error records are the shared Sofdec ones because both are
 * handed to the application verbatim. */
#define MPV_HN_SIZE      0x0DC0
#define MPV_HN_STATE_FREE 1
#define MPV_HN_STATE_USED 2

/* MpvHn::usrKind */
#define MPV_USR_SEQ 1
#define MPV_USR_GOP 2
#define MPV_USR_PIC 3

/* Where one 8x8 block goes */
typedef struct MpvMcBlk {
    u8* dst;                /* +0x0 */
    s32 pitch;              /* +0x4 bytes between two lines */
} MpvMcBlk;                 /* 0x8 */

/* The six blocks of a macroblock (JP: MPVCMC_InitMcOiRt, mpvcmc_InitMcOiTa) */
typedef struct MpvMcOi {
    s32 ccnt;               /* +0x0 */
    MpvMcBlk blk[6];        /* +0x4 [0..1] chroma, [2..5] luma */
} MpvMcOi;                  /* 0x34 */

/* One frame buffer.  mpvumc_OneReadMb reads the first two planes with the
 * 8-pixel kernels and the third with the 16-pixel ones. */
typedef struct MpvRfb {
    u8* c0;                 /* +0x0 first chroma plane */
    u8* c1;                 /* +0x4 second chroma plane */
    u8* y;                  /* +0x8 luma plane */
    s16 cpitch;             /* +0xc bytes between two chroma lines */
    s16 ypitch;             /* +0xe bytes between two luma lines */
} MpvRfb;                   /* 0x10 */

struct MpvMcPrm;

typedef void (*MpvMcFn)(struct MpvMcPrm* prm);

/* Arguments of the kernels in mpv_mc.c and mpv_mcy.c */
typedef struct MpvMcPrm {
    MpvMcFn func08[4];      /* +0x00 JP: mpvmc_oneref1p_func_table, all zero */
    u8  _pad0x10[0x08];     /* +0x10 */
    u8* dst;                /* +0x18 8 bytes a line */
    u8  _pad0x1c[0x04];     /* +0x1c */
    u32 pitch;              /* +0x20 of the reference */
    u8* ref0;               /* +0x24 */
    u8* ref1;               /* +0x28 half a pixel further */
    u8  _pad0x2c[0x08];     /* +0x2c */
    MpvMcFn func16[4];      /* +0x34 JP: mpvmc16_oneref1p_func_table, all zero */
} MpvMcPrm;                 /* 0x44 */

struct MpvHn;

/* Puts one predicted or intra macroblock into the output frame (mpv_umc.c) */
typedef void (*MpvMbFn)(struct MpvHn* hn);
/* Accounts for n skipped macroblocks */
typedef void (*MpvSkipFn)(struct MpvHn* hn, s32 n);
/* Decodes the macroblocks of one slice (mpv_dec.c) */
typedef s32 (*MpvMbsFn)(struct MpvHn* hn, SJ sj);

/* Where the application wants the user data that follows a header
 * (MPV_SetUsrSj); one per kind of header */
typedef struct MpvUsrSj {
    SJ sj;                                 /* +0x0 */
    void (*func)(void* obj, s32 kind);     /* +0x4 called after the data went in */
    void* obj;                             /* +0x8 */
} MpvUsrSj;                 /* 0xc */

/* Motion-vector pair.  Field names follow mpv_dec.c's c90[4]/ca0/ca4/ca8/cac
 * block at 0xc90; the backward copy at 0xcb4 has the same shape. */
typedef struct MpvMvPair {
    s32 c90;                /* +0x00 full_pel bit of the picture header */
    s32 rSize;              /* +0x04 f_code - 1 */
    s32 rShift;             /* +0x08 27 - rSize */
    s32 f;                  /* +0x0c 1 << rSize */
    s32 ca0;                /* +0x10 */
    s32 ca4;                /* +0x14 */
    s32 ca8;                /* +0x18 */
    s32 cac;                /* +0x1c */
} MpvMvPair;                /* 0x20 */

/* Input of mpvumc_OneMakeMb and mpvumc_BiMakeMb */
typedef struct MpvMcWork {
    u8* clip;               /* +0x0 clips a pixel to 0..255 */
    s16* coef;              /* +0x4 output of the inverse DCT */
    u8* src;                /* +0x8 prediction from the first reference */
    u8* src2;               /* +0xc prediction from the second reference */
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
    u8  iqm[64];            /* 0x300 intra quantiser matrix (JP: mpvbdec_dfl_iqm) */
    u8  niqm[64];           /* 0x340 non-intra quantiser matrix */
    u8  mcWork[0x600];      /* 0x380 motion-compensation work area */
    u32 bitsHi;             /* 0x980 bit accumulator, high word */
    u32 bitsLo;             /* 0x984 bit accumulator, low word */
    s32 bitCnt;             /* 0x988 bit count in the accumulator */
    u8* bitPtr;             /* 0x98c word cursor of the coded stream */
    u32 vlcTbl[7];          /* 0x990 copied-in code-table addresses */
    s8* zigzag;             /* 0x9ac scan order the matrices are stored with */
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
    MpvMcPrm mcPrm;         /* 0xa4c */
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
    u8  errInfo[0xbe8 - 0xbdc]; /* 0xbdc MPVERR error record prefix */
    s32 field_0xbe8;        /* 0xbe8 number of errors met */
    s32 field_0xbec;        /* 0xbec */
    MpvRfb fwdRfb;          /* 0xbf0 forward reference */
    MpvRfb bwdRfb;          /* 0xc00 backward reference; the output of a P picture */
    MpvRfb userRfb;         /* 0xc10 output buffers of the application */
    u8* rfbWork;            /* 0xc20 work area, used if userRfb is not usable */
    u8  _pad0xc24[0xc34 - 0xc24];
    MpvRfb outRfb;          /* 0xc34 output of the current picture */
    s32 aspect;             /* 0xc44 pel_aspect_ratio of the sequence header */
    s32 bitRate;            /* 0xc48 */
    s32 vbvSize;            /* 0xc4c vbv_buffer_size */
    s32 loadIqm;            /* 0xc50 load_intra_quantizer_matrix */
    s32 closedGop;          /* 0xc54 */
    s32 brokenLink;         /* 0xc58 */
    s32 vbvDelay;           /* 0xc5c */
    MpvMbsFn mbsFunc;       /* 0xc60 slice decoder for the type of the picture */
    MpvSkipFn skipFunc;     /* 0xc64 */
    void (*c68)(void*);     /* 0xc68 */
    void (*c6c)(void*);     /* 0xc6c */
    MpvMbFn intraFunc;      /* 0xc70 */
    MpvMbFn mcFunc;         /* 0xc74 prediction of the last macroblock, repeated by skipped ones */
    MpvMbFn backwardFunc;   /* 0xc78 */
    MpvMbFn forwardFunc;    /* 0xc7c */
    MpvMbFn bidirectFunc;   /* 0xc80 */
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
    s32 mbY;                /* 0xcdc position of the macroblock */
    s32 mbX;                /* 0xce0 */
    s32 mbLast;             /* 0xce4 index of the last macroblock */
    u8  _pad0xce8[0x04];    /* 0xce8 */
    s32 cbp;                /* 0xcec bit 31 = the first block has coefficients */
    // name-guess: intra-block source pointers at 0xcf0/4/8.
    u32 intraSrc[3];        /* 0xcf0..0xcf8 */
    // name-guess: MPV_DecodeFrmSj/MPV_RequestStop compare this with 2 (MPEG2 video).
    s32 codecMode;          /* 0xcfc codec selector */
    s32 stcCode[3];         /* 0xd00 numbers of the "STCCODE" user data; [0] == 8 =
                             * block functions stay as they are */
    u8* plane[6];           /* 0xd0c reference plane pointers handed to MC */
    s32 field_0xd24;        /* 0xd24 non-zero = the last slice had an error */
    s32 field_0xd28;        /* 0xd28 number of recoveries */
    SJCK ck;                /* 0xd2c piece of the stream being decoded */
    u8  _pad0xd34[0x04];    /* 0xd34 */
    s32 idcPrec;            /* 0xd38 from the "IDCPREC" user data: 0 or 3 */
    // name-guess: intra/non-intra decode callbacks and their quantiser params.
    MpvIntraFn intraFn;     /* 0xd3c */
    MpvIntraFn nintraFn;    /* 0xd40 */
    u32 field_0xd44;        /* 0xd44 */
    u8  _pad0xd48[4];       /* 0xd48 */
    void* dcSizTblY;        /* 0xd4c DC size table of luminance blocks */
    void* dcSizTblC;        /* 0xd50 DC size table of chrominance blocks */
    void* m2v;              /* 0xd54 motion-vector helper (MPVM2V_Create) */
    s32 usrKind;            /* 0xd58 header the next user data belongs to, MPV_USR_* */
    MpvUsrSj usrSj[4];      /* 0xd5c indexed by usrKind */
    u8* picUsr;             /* 0xd8c user data of the picture */
    s32 picUsrBufSiz;       /* 0xd90 */
    s32 picUsrSiz;          /* 0xd94 */
    u8  _pad0xd98[0x04];    /* 0xd98 */
    s32 refCnt;             /* 0xd9c I and P pictures since the last GOP header */
    s32 bCnt;               /* 0xda0 B pictures since the last I or P picture */
    u8  _pad0xda4[0x04];    /* 0xda4 */
    // name-guess: MPV_RequestStop sets this to 1 to request decoder shutdown.
    u32 stopRequest;        /* 0xda8 stop flag */
    u8  _pad0xdac[MPV_HN_SIZE - 0xdac];
} MpvHn;                    /* 0xDC0 */

/* Cache hint for the line of the reference that is read next */
#ifdef __MWERKS__
static inline void mpv_Dcbt(register const void* p, register s32 ofs) {
    asm { dcbt p, ofs }
}
static inline void mpv_Dcbt0(register const void* p) {
    asm { dcbt r0, p }
}
#else
#define mpv_Dcbt(p, ofs) ((void)0)
#define mpv_Dcbt0(p)     ((void)0)
#endif

/* Average of the four bytes of two words, rounded up */
#define AVG4(a, b)                                                                \
    (((((a) ^ (b)) & 0xFEFEFEFE) >> 1) + ((a) & (b)) + (((a) ^ (b)) & 0x01010101))

#endif

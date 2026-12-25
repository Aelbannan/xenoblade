#ifndef CRIWARE_SOFDEC_MPV_TYPES_H
#define CRIWARE_SOFDEC_MPV_TYPES_H

#include <types.h>

#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* Decoder handle as the callers of the MPV_* functions see it; inside the
 * library it is an MpvHn.  Two types: the functions keep a copy of the handle
 * that the compiler would otherwise drop. */
typedef struct MPV_OBJ* MPV;

/* Values of MpvHn::state */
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

struct MpvMcPrm;

typedef void (*MpvMcFn)(struct MpvMcPrm* prm);

/* Arguments of the kernels in mpv_mc.c and mpv_mcy.c */
typedef struct MpvMcPrm {
    MpvMcFn func08[4];      /* +0x00 JP: mpvmc_oneref1p_func_table, all zero */
    u8  field_0x10[0x08];     /* +0x10 */
    u8* dst;                /* +0x18 8 bytes a line */
    u8  field_0x1c[0x04];     /* +0x1c */
    u32 pitch;              /* +0x20 of the reference */
    u8* ref0;               /* +0x24 */
    u8* ref1;               /* +0x28 half a pixel further */
    u8  field_0x2c[0x08];     /* +0x2c */
    MpvMcFn func16[4];      /* +0x34 JP: mpvmc16_oneref1p_func_table, all zero */
} MpvMcPrm;                 /* 0x44 */

struct MpvHn;

/* Bits of MpvHn::mbType, macroblock_type of the standard; an I picture has only
 * MPV_MB_INTRA and MPV_MB_QUANT */
#define MPV_MB_INTRA    0x01
#define MPV_MB_PATTERN  0x02
#define MPV_MB_BACKWARD 0x04
#define MPV_MB_FORWARD  0x08
#define MPV_MB_QUANT    0x10
#define MPV_MB_DECODED  0x20   /* the type came with the address increment */

/* Index of MpvHn::mcFunc; 1..3 are the two direction bits of the type */
#define MPV_MC_LAST     0      /* of the last macroblock, repeated by skipped ones */
#define MPV_MC_BACKWARD 1
#define MPV_MC_FORWARD  2
#define MPV_MC_BIDIRECT 3

/* Puts one predicted or intra macroblock into the output frame (mpv_umc.c) */
typedef void (*MpvMbFn)(struct MpvHn* hn);
/* Accounts for n skipped macroblocks */
typedef void (*MpvSkipFn)(struct MpvHn* hn, s32 n);
/* Decodes the coefficients of the six blocks (mpv_cdec.c) */
typedef s32 (*MpvBlksFn)(struct MpvHn* hn);
/* Decodes the macroblocks of one slice (mpv_dec.c) */
typedef s32 (*MpvMbsFn)(struct MpvHn* hn, SJ sj);

/* Where the application wants the user data that follows a header
 * (MPV_SetUsrSj); one per kind of header */
typedef struct MpvUsrSj {
    SJ sj;                                 /* +0x0 */
    void (*func)(void* obj, s32 kind);     /* +0x4 called after the data went in */
    void* obj;                             /* +0x8 */
} MpvUsrSj;                 /* 0xc */

/* Motion vector of one direction with what is needed to decode it */
typedef struct MpvMvPair {
    s32 fullPel;            /* +0x00 full_pel bit of the picture header */
    s32 rSize;              /* +0x04 f_code - 1 */
    s32 rShift;             /* +0x08 27 - rSize */
    s32 f;                  /* +0x0c 1 << rSize */
    s32 predX;              /* +0x10 predictors */
    s32 predY;              /* +0x14 */
    s32 x;                  /* +0x18 vector in half pixels */
    s32 y;                  /* +0x1c */
} MpvMvPair;                /* 0x20 */

/* Input of mpvumc_OneMakeMb and mpvumc_BiMakeMb */
typedef struct MpvMcWork {
    u8* clip;               /* +0x0 clips a pixel to 0..255 */
    s16* coef;              /* +0x4 output of the inverse DCT */
    u8* src;                /* +0x8 prediction from the first reference */
    u8* src2;               /* +0xc prediction from the second reference */
} MpvMcWork;                /* 0x10 */

/* Conditions of MPV_SetCond */
#define MPV_NUM_COND 16

/* Coefficients of one 8x8 block */
typedef s16 MpvCoef[64];

/* The block mpvabdec.c decodes and what it needs for it */
typedef struct MpvBlk {
    s32 run;                /* +0x00 of the last code */
    s32 level;              /* +0x04 */
    u32 sign;               /* +0x08 1 = negative */
    u32 codeLen;            /* +0x0c */
    s32 first;              /* +0x10 */
    s32 last;               /* +0x14 position of the last coefficient, negative if there are more */
    u8  field_0x18[0x04];   /* +0x18 */
    s16* coef;              /* +0x1c output */
    u8* qm;                 /* +0x20 quantiser matrix */
    s32 quant;              /* +0x24 quantiser_scale */
    s32* dcPred;            /* +0x28 predictor of the DC coefficient */
    u8* dcSizTbl;           /* +0x2c */
    s32 isInter;            /* +0x30 1 = not an intra macroblock */
} MpvBlk;                   /* 0x34 */

/* Decodes one block and returns MpvBlk::last (mpvabdec.c) */
typedef s32 (*MpvBlkFn)(struct MpvHn* hn, MpvBlk* blk);

/* A run/level table and the number of bits its codes are shifted down by */
typedef struct MpvRunLevel {
    s16* tbl;               /* +0x0 */
    u32 shift;              /* +0x4 */
} MpvRunLevel;              /* 0x8 */

/* Tables all handles share, kept in the locked cache if there is one.  Lies
 * behind the handles in the work area of MPV_Init. */
typedef struct MpvTblWork {
    u8  field_0x0000[0x1100]; /* 0x0000 */
    s16 bitMsk[16];           /* 0x1100 mpvbdec_bitmsk */
    s8  zigzag[64];           /* 0x1120 scan order in the order of the inverse DCT */
    s16 scaleTbl[64];         /* 0x1160 DCT_IsrInitScaleTbl */
    u8  groupTbl[0x20];       /* 0x11e0 */
    MpvRunLevel runLevel[6];  /* 0x1200 */
    u32 vlcTbl[0x16c];        /* 0x1230 MPVVLC_Init */
    u8  clipTbl[0x400];       /* 0x17e0 mpv_clip_0_255_tbl */
} MpvTblWork;                 /* 0x1be0 */

/* What MPV_Init sets up; the conditions are the defaults for new handles */
typedef struct MpvLibWork {
    s32 cond[MPV_NUM_COND]; /* 0x00 MPV_SetCond */
    u8  field_0x40[0x08];   /* 0x40 */
    u32 hid2;               /* 0x48 HID2 register, bit 28 = the locked cache is on: dcbi and dcbz_l may be used */
    u8* hnEnd;              /* 0x4c end of the handles */
    MpvTblWork* tbl;        /* 0x50 */
    s32 hnNum;              /* 0x54 number of handles */
    struct MpvHn* hn;       /* 0x58 the handles */
} MpvLibWork;               /* 0x5c */

/* Registered error function and the last error (mpv_err.c) */
typedef void (*MpvErrFn)(void* obj, s32 err);

typedef struct MpvErrInf {
    MpvErrFn func;          /* +0x00 */
    void* obj;              /* +0x04 */
    u32 code;               /* +0x08 */
    s32 numErr;             /* +0x0c number of errors met */
    s32 numRcv;             /* +0x10 recoveries */
} MpvErrInf;                /* 0x14 */

typedef struct MpvHn {
    MpvCoef coef[6];   /* 0x000 coefficients: Cb, Cr, four of Y */
    u8  iqm[64];            /* 0x300 intra quantiser matrix (JP: mpvbdec_dfl_iqm) */
    u8  niqm[64];           /* 0x340 non-intra quantiser matrix */
    u8  mcWork[0x600];      /* 0x380 motion-compensation work area */
    u32 bitsHi;             /* 0x980 bit accumulator, high word */
    u32 bitsLo;             /* 0x984 bit accumulator, low word */
    s32 bitCnt;             /* 0x988 bit count in the accumulator */
    u32* bitPtr;            /* 0x98c next word of the coded stream */
    u32* runLevel8;         /* 0x990 run/level tables, named for the leading zeros of the code */
    s16* runLevel4;         /* 0x994 */
    s16* runLevel2;         /* 0x998 */
    s16* runLevel1;         /* 0x99c */
    s16* runLevel0a;        /* 0x9a0 */
    s16* runLevel0b;        /* 0x9a4 */
    s16* runLevel0c;        /* 0x9a8 */
    s8* zigzag;             /* 0x9ac scan order the matrices are stored with */
    s16* bitMsk;            /* 0x9b0 the following point into MpvTblWork */
    s16* scaleTbl;          /* 0x9b4 */
    u8* groupTbl;           /* 0x9b8 */
    MpvRunLevel* runLevel;  /* 0x9bc */
    u8* clipTbl;            /* 0x9c0 clip table (0x180 = unity entry) */
    MpvBlk blk;             /* 0x9c4 */
    u8  field_0x9f8[0x18];
    u32 dctCntFwd;          /* 0xa10 forward DCT count (MPV_GetDctCnt) */
    u32 dctCntBwd;          /* 0xa14 backward DCT count */
    u8  field_0xa18[0x34];
    MpvMcPrm mcPrm;         /* 0xa4c */
    MpvMcWork mcKernel;     /* 0xa90 MC kernel working set */
    MpvMcOi mcOiRt;         /* 0xaa0 output descriptor for the output frame */
    MpvMcOi mcOiTa;         /* 0xad4 output descriptor for the MC work area */
    s32 state;              /* 0xb08 MPV_HN_STATE_* */
    u32 field_0xb0c;        /* 0xb0c */
    s32 cond[MPV_NUM_COND]; /* 0xb10 MPV_SetCond */
    s32 mbCbNum;            /* 0xb50 macroblocks between two calls of mbCb */
    void (*mbCb)(void* obj); /* 0xb54 MPV_SetMbCb */
    void* mbCbObj;          /* 0xb58 */
    SfdMpvPicAtr picAtr;    /* 0xb5c attributes of the current picture */
    MpvErrInf errInf;       /* 0xbdc */
    SfdMpvFrmPara para;     /* 0xbf0 parameters of MPV_DecodeFrmSj */
    SfdYccPlane outRfb;     /* 0xc34 output of the current picture */
    s32 aspect;             /* 0xc44 pel_aspect_ratio of the sequence header */
    s32 bitRate;            /* 0xc48 */
    s32 vbvSize;            /* 0xc4c vbv_buffer_size */
    s32 loadIqm;            /* 0xc50 load_intra_quantizer_matrix */
    s32 closedGop;          /* 0xc54 */
    s32 brokenLink;         /* 0xc58 */
    s32 vbvDelay;           /* 0xc5c */
    MpvMbsFn mbsFunc;       /* 0xc60 slice decoder for the type of the picture */
    MpvSkipFn skipFunc;     /* 0xc64 */
    MpvBlksFn intraBlksFunc;  /* 0xc68 */
    MpvBlksFn nintraBlksFunc; /* 0xc6c */
    MpvMbFn intraFunc;      /* 0xc70 */
    MpvMbFn mcFunc[4];      /* 0xc74 indexed by MPV_MC_* */
    void (*idctFunc)(s16* coef, s32 last); /* 0xc84 inverse DCT of one block */
    u8  field_0xc88[0x04];  /* 0xc88 */
    s32 quantScale;         /* 0xc8c quantiser_scale */
    MpvMvPair fwdMv;        /* 0xc90 forward motion params */
    u8  field_0xcb0[0x04];   /* 0xcb0 */
    MpvMvPair backMv;       /* 0xcb4 backward motion params */
    u8  field_0xcd4[0x04];   /* 0xcd4 */
    s32 mbIndex;            /* 0xcd8 */
    s32 mbY;                /* 0xcdc position of the macroblock */
    s32 mbX;                /* 0xce0 */
    s32 mbLast;             /* 0xce4 index of the last macroblock */
    s32 mbType;             /* 0xce8 MPV_MB_* */
    s32 cbp;                /* 0xcec bit 31 = the first block has coefficients */
    s32 dcPred[3];          /* 0xcf0 predictors of the DC coefficients: Y, Cb, Cr */
    s32 codecMode;          /* 0xcfc name-guess: 2 = MPEG-2 video */
    s32 stcCode[3];         /* 0xd00 numbers of the "STCCODE" user data; [0] == 8 =
                             * block functions stay as they are */
    s16* blkCoef[6];        /* 0xd0c the blocks of coef in coding order: four of Y, Cb, Cr */
    s32 sliceFail;          /* 0xd24 the last slice had an error, MPVHDEC_RecoverSj() has to skip ahead */
    s32 rcvCnt;             /* 0xd28 recoveries */
    SJCK ck;                /* 0xd2c piece of the stream being decoded */
    s32 ckBit;              /* 0xd34 bits already used of the first byte of ck */
    s32 idcPrec;            /* 0xd38 from the "IDCPREC" user data: 0 or 3 */
    MpvBlkFn intraBlkFunc;  /* 0xd3c */
    MpvBlkFn nintraBlkFunc; /* 0xd40 */
    u32 field_0xd44;        /* 0xd44 */
    s32 mbCbCnt;            /* 0xd48 macroblocks left until the next call of mbCb */
    u8* dcSizTblY;          /* 0xd4c DC size table of luminance blocks */
    u8* dcSizTblC;          /* 0xd50 DC size table of chrominance blocks */
    void* m2v;              /* 0xd54 MPEG-2 decoder, never there (MPVM2V_Create) */
    s32 usrKind;            /* 0xd58 header the next user data belongs to, MPV_USR_* */
    MpvUsrSj usrSj[4];      /* 0xd5c indexed by usrKind */
    u8* picUsr;             /* 0xd8c user data of the picture */
    s32 picUsrBufSiz;       /* 0xd90 */
    s32 picUsrSiz;          /* 0xd94 */
    u8  field_0xd98[0x04];    /* 0xd98 */
    s32 refCnt;             /* 0xd9c I and P pictures since the last GOP header */
    s32 bCnt;               /* 0xda0 B pictures since the last I or P picture */
    s32 sliceErr;           /* 0xda4 cleared for each slice, returned to MPVSL_DecPicture */
    s32 stopRequest;        /* 0xda8 name-guess: 1 = MPV_RequestStop was called */
    u8  field_0xdac[0x14];  /* 0xdac */
} MpvHn;                    /* 0xdc0 */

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

#pragma once

#include <types.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/*
 * Layout of the mwPly (MWSFD) movie-player handle, shared by the mwply
 * modules.  One handle is 0x690 bytes; the player pool (mwsfdsvr) carries a
 * slot per open stream.  Offsets come from the retail access patterns of the
 * units that share the object (mwsfdcre, mwsfdfrm, mwsfdsfx, ...); members
 * whose meaning is still unknown keep the `field_0x....` spelling with their
 * offset recorded.
 */

/* Per-frame FX conversion record at handle+0xE0 (8 of them, stride 0x38).
 * The SFD stream header selects one per multiplexed frame; mwsfdfrm turns it
 * into the frame information and mwsfdsfx reads the FX type and the column /
 * field adjustment flags from it. */
typedef struct MwlSfdFrame {
    s32 state;             /* 0x00 1 = entry in use */
    u8  field_0x04[0x0c];  /* 0x04 */
    s32 picW;              /* 0x10 picture width of the frame */
    s32 picH;              /* 0x14 picture height of the frame */
    s32 colAdj;            /* 0x18 column adjustment supported */
    s32 colAdjFile;        /* 0x1c column adjustment of the file */
    s32 field_0x20;        /* 0x20 */
    s32 fxType;            /* 0x24 FX conversion type (mwPlyFxCnvFrm*) */
    u8  field_0x28[0x10];  /* 0x28 */
} MwlSfdFrame;             /* 0x38 */

/* Picture user buffer descriptor (handle+0x4a4): the caller's buffer, its
 * byte size and the line count it holds.  mwPlyAttachPicUsrBuf() validates the
 * size against the height, MWSFCRE_AttachPicUsrBuf() hands it to the SFD
 * core. */
typedef struct MwsfPicUsrBuf {
    void* buf;      /* 0x00 */
    s32 size;       /* 0x04 */
    s32 count;      /* 0x08 */
} MwsfPicUsrBuf;

/* One converted frame-information record (0xA8 bytes).  mwsfdfrm builds it
 * from the SFD stream header (mwl_convFrmInfFromSFD) and hands it to the SFX
 * layer, which reads the frame slot at +0x38 and the SUD data pointer/size at
 * +0xA0/+0xA4. */
typedef struct MwsfdYccPlane {
    u8* y;                  /* 0x00 plane addresses */
    u8* cb;                 /* 0x04 */
    u8* cr;                 /* 0x08 */
    s32 ypitch;             /* 0x0c line pitches */
    s32 cbpitch;            /* 0x10 */
    s32 crpitch;            /* 0x14 */
} MwsfdYccPlane;            /* 0x18 */

typedef struct MwlSfdFrmInf {
    u8* bufAdr;             /* 0x00 frame buffer */
    s32 field_0x04;         /* 0x04 */
    s32 bufFmt;             /* 0x08 MwsfdBufFmt, 1-3 */
    s32 width;              /* 0x0c */
    s32 height;             /* 0x10 */
    s32 field_0x14;         /* 0x14 */
    s32 field_0x18;         /* 0x18 */
    s32 field_0x1c;         /* 0x1c */
    s32 field_0x20;         /* 0x20 */
    s32 field_0x24;         /* 0x24 */
    s32 field_0x28;         /* 0x28 */
    s32 field_0x2c;         /* 0x2c */
    s32 field_0x30;         /* 0x30 */
    s32 field_0x34;         /* 0x34 */
    s32 field_0x38;         /* 0x38 frame slot index */
    s32 field_0x3c;         /* 0x3c */
    s32 field_0x40;         /* 0x40 */
    s32 field_0x44;         /* 0x44 */
    s32 field_0x48;         /* 0x48 */
    s32 field_0x4c;         /* 0x4c */
    s32 field_0x50;         /* 0x50 */
    s32 field_0x54;         /* 0x54 */
    u8  _58[0x10];          /* 0x58..0x67 */
    u8  field_0x68[0x38];   /* 0x68..0x9f */
    char* sudDat;           /* 0xa0 SUD data pointer */
    s32 sudLen;             /* 0xa4 SUD data size */
} MwlSfdFrmInf;             /* 0xa8 */

/* One 16-byte entry in the 32-slot stream description table at handle+0x2A4:
 * whether the stream is present, its channel mode, sampling rate and stream id. */
typedef struct MwsfSndInf {
    s32 used;       /* 0x00 1 = stream in use */
    s32 ch;         /* 0x04 channel mode */
    s32 rate;       /* 0x08 sampling rate */
    s32 stmId;      /* 0x0c stream id */
} MwsfSndInf;       /* 0x10 */

/* Sub-object at handle+0x5D8 and +0x600: state of one stereo stream. */
typedef struct MwsfSstHn {
    s32 state;             /* 0x00 1 = enabled */
    u8  field_0x04[0x14];  /* 0x04..0x17 */
    s32 enable;            /* 0x18 1 = channel selection valid */
    s32 ch;                /* 0x1c selected channel */
    u8  field_0x20[0x08];  /* 0x20..0x27 */
} MwsfSstHn;               /* 0x28 */

/* Creation parameters of a player, given to mwPlyCreateSofdec() and copied
 * into the handle.  The type and the names of the buffmt and outer_frmpool
 * members come from the texts of the checks in mwsfdcre. */
typedef struct MwsfdCrePrm {
    s32 fmt;                /* 0x00 stream format (1-3, 6-11) */
    s32 maxBps;             /* 0x04 highest bit rate of the streams */
    s32 width;              /* 0x08 largest picture width */
    s32 height;             /* 0x0c largest picture height */
    s32 numFrm;             /* 0x10 frame buffers besides the two reference frames */
    s32 maxStm;             /* 0x14 streams the ring buffer has to hold */
    u8* work;               /* 0x18 work area, NULL to use the malloc function */
    s32 workSiz;            /* 0x1c its size */
    s32 compoMode;          /* 0x20 MWSFSFX_SetCompoMode() */
    s32 buffmt;             /* 0x24 frame buffer format, 0-3 */
    s32 outerFrmPoolNum;    /* 0x28 frame buffers given by the caller */
    s32 outerFrmPoolSiz;    /* 0x2c size of each */
    u8** outerFrmPoolPtr;   /* 0x30 their addresses */
    s32 field_0x34;         /* 0x34 */
    s32 field_0x38;         /* 0x38 nonzero: size the ring buffer by the time below */
    f32 field_0x3c;         /* 0x3c seconds of stream to buffer */
    s32 field_0x40;         /* 0x40 */
    s32 field_0x44;         /* 0x44 */
    s32 field_0x48;         /* 0x48 */
} MwsfdCrePrm;              /* 0x4c */

/* MWSFDPLY movie-player handle (one slot per 0x690 bytes). Partial layout
 * covering the fields touched by the creator helpers in this TU. */
struct SFXHandle;

typedef struct MWSFDPLY {
    s32 enable;             /* 0x000 */
    s32 stat;               /* 0x004 player state, see mwPlyGetRareStat() */
    MwsfdCrePrm prm;        /* 0x008 parameters it was created with */
    u32 field_0x54;         /* 0x054 */
    SfdHandle* sfd;         /* 0x058 */
    void* stm;              /* 0x05c */
    u32 field_0x60;         /* 0x060 */
    void* lsc;              /* 0x064 */
    s32 compoMode;          /* 0x068 composition mode, 0 = take it from the stream */
    s32 curCompoMode;       /* 0x06c the one in use */
    u32 field_0x70;         /* 0x070 */
    u32 field_0x74;         /* 0x074 */
    u32 field_0x78;         /* 0x078 */
    u8 pad_0x7c[0x08];      /* 0x07c..0x083 */
    u32 field_0x84;         /* 0x084 */
    u32 field_0x88;         /* 0x088 */
    u32 field_0x8c;         /* 0x08c */
    s8 field_0x90;          /* 0x090 concat-play flag */
    s8 field_0x91;          /* 0x091 */
    s8 field_0x92;          /* 0x092 pause/seek flag */
    s8 field_0x93;          /* 0x093 */
    u32 field_0x94;         /* 0x094 */
    void* field_0x98;        /* 0x098 current frame (passed to SFD_RelFrm) */
    s32 field_0x9c;          /* 0x09c */
    s32 field_0xa0;          /* 0x0a0 */
    u32 field_0xa4;         /* 0x0a4 */
    s32 picStruct;          /* 0x0a8 picture structure, 1-3 */
    s32 chromaFmt;          /* 0x0ac chroma format, 1-3 */
    s32 field_0xb0;         /* 0x0b0 */
    s32 field_0xb4;         /* 0x0b4 */
    s32 field_0xb8;         /* 0x0b8 */
    s32 chromaPosX;         /* 0x0bc chroma sample position, 0 or 1 */
    s32 chromaPosY;         /* 0x0c0 */
    s32 field_0xc4;         /* 0x0c4 */
    struct SFXHandle* sfx;  /* 0x0c8 */
    void* compoWork;        /* 0x0cc */
    u32 compoWorkSize;      /* 0x0d0 */
    u8 field_0xd4[0x04];    /* 0x0d4..0x0d7 */
    s32 frmIdx;             /* 0x0d8 index of the frame being converted */
    u8 field_0xdc[0x04];    /* 0x0dc..0x0df */
    MwlSfdFrame frmFx[8];   /* 0x0e0 per-frame FX conversion records */
    s32 audInfEnable;       /* 0x2a0 1 = stream description table is ready */
    MwsfSndInf audInf[32];  /* 0x2a4..0x4a3 32 stream descriptions */
    MwsfPicUsrBuf picUsr;   /* 0x4a4 picture user buffer description */
    u8 pad_0x4b0[0x0c];     /* 0x4b0..0x4bb */
    MwsfPicUsrBuf* picUsrTgt; /* 0x4bc the one in use, &picUsr or the caller's */
    SJ ainfSj;              /* 0x4c0 AddIn file SJ object */
    u8* ainfBuf;            /* 0x4c4 AddIn file SJ work buffer */
    u32 ainfBufSize;        /* 0x4c8 its byte size */
    u8* tagBuf;             /* 0x4cc CRITAGS copy destination */
    u8 field_0x4d0[0x04];   /* 0x4d0 */
    s32 tagState;           /* 0x4d4 -1 until MWSFTAG_InitTagInf */
    s32 tagValid;           /* 0x4d8 1 = tag information available */
    SJCK tag;               /* 0x4dc CRITAGS block, a zero address when there is none */
    u8 field_0x4e4[0x04];   /* 0x4e4 */
    void* field_0x4e8;      /* 0x4e8 */
    u32 field_0x4ec;        /* 0x4ec */
    u8 pad_0x4f0[0x10];     /* 0x4f0..0x4ff */
    SJ sj;                  /* 0x500 stream supply in use: rbf, uni or the caller's */
    SJ rbf;                 /* 0x504 ring buffer filled by the stream reader */
    u8* rbfBuf;             /* 0x508 its memory */
    s32 rbfSiz;             /* 0x50c its size */
    s32 rbfExt;             /* 0x510 its mirrored tail */
    s32 usrSjType;          /* 0x514 SFD_SJ_* of the caller's supply */
    u8* usrSjBuf;           /* 0x518 */
    s32 usrSjSiz;           /* 0x51c */
    s32 usrSjExt;           /* 0x520 */
    SJ uni;                 /* 0x524 chunk pool for playback from memory */
    u8* uniWork;            /* 0x528 its work area */
    s32 uniWorkSiz;         /* 0x52c its size */
    u8 pad_0x530[0x10];     /* 0x530..0x53f */
    u8* heapTop;            /* 0x540 prm.work, cut up by criware_803A0BA8() */
    s32 heapSiz;            /* 0x544 its size */
    u8* heapPos;            /* 0x548 first free byte */
    u32 heapUsed;           /* 0x54c bytes handed out */
    u8 pad_0x550[0x04];     /* 0x550..0x553 */
    s32 mallocNum;          /* 0x554 blocks allocated by criware_803A3AE4() */
    u8* mallocAdr[32];      /* 0x558 */
    MwsfSstHn sst[2];       /* 0x5d8 stereo stream sub-objects */
    u8 field_0x628[0x0C];   /* 0x628..0x633 */
    s32* skg;               /* 0x634 key generator work, its first word is the used flag */
    s32 field_0x638;        /* 0x638 */
    u32 field_0x63c;        /* 0x63c */
    u32 field_0x640;        /* 0x640 */
    u32 field_0x644;        /* 0x644 */
    u8 pad_0x648[0x04];     /* 0x648..0x64b */
    u32 field_0x64c;        /* 0x64c */
    u8 pad_0x650[0x10];     /* 0x650..0x65f */
    u32 field_0x660;        /* 0x660 */
    u32 field_0x664;        /* 0x664 */
    u32 field_0x668;        /* 0x668 */
    u32 field_0x66c;        /* 0x66c */
    u32 field_0x670;        /* 0x670 */
    u32 field_0x674;        /* 0x674 */
    u32 field_0x678;        /* 0x678 */
    u32 field_0x67c;        /* 0x67c */
    u32 field_0x680;        /* 0x680 */
    s32 field_0x684;        /* 0x684 copied picture width */
    s32 field_0x688;        /* 0x688 frame count */
    s32 field_0x68c;        /* 0x68c computed frame duration */
} MWSFDPLY;             /* 0x690 */

/* Library work area returned by MWSFLIB_GetLibWorkPtr() */
typedef struct MWSFDLibWork {
    u8 field_0x00[0x04];     /* 0x00 */
    f32 fps;                 /* 0x04 vertical sync rate */
    u32 dispCycle;           /* 0x08 vertical syncs per server call */
    u32 dispLatency;         /* 0x0c */
    u32 field_0x10;          /* 0x10 */
    u8 field_0x14[0x28 - 0x14];
    void* (*mallocFn)(void* obj, s32 size); /* 0x28 mwPlySetMallocFunc() */
    void (*freeFn)(void* obj, void* ptr);   /* 0x2c */
    void* mallocObj;         /* 0x30 */
    u8 field_0x34[0x04];     /* 0x34 */
    u32 usePicUsr;           /* 0x38 */
    u32 pauseBdr;            /* 0x3c */
    u8 field_0x40[0x5c - 0x40];
    u32 field_0x5c;          /* 0x5c */
    u8 field_0x60[0x68 - 0x60];
    u32 errCode;             /* 0x68 */
    u8 field_0x6c[0x04];     /* 0x6c */
    MWSFDPLY ply[8];         /* 0x70 the players */
    u32 field_0x34f0;        /* 0x34f0 */
    s32 numPly;              /* 0x34f4 players created */
} MWSFDLibWork;              /* 0x34f8 */

extern SfdTraceCtx* gpMwPlyTraceCb;

/* memory of a player (mwsfd_mem part of code_803A3AE4) */
void criware_803A3A48(MWSFDPLY* self);
u8* criware_803A3AE4(MWSFDPLY* self, s32 size);
void criware_803A3B98(MWSFDPLY* self);
s32 fn_803A7320(MWSFDPLY* self);
int fn_803A7328(void);
u8* criware_803A0BA8(MWSFDPLY* self, u32 size);
u8* criware_803A0BDC(s32 size);
void criware_803A0C1C(MWSFDPLY* self, u8* ptr);
void criware_803A0C20(u8* ptr);

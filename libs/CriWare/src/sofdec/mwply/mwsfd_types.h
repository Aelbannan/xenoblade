#pragma once

#include <types.h>
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/adx/lsc/lsc.h"
#include "libs/CriWare/src/adx/sj/sj.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/*
 * Layout of the mwPly (MWSFD) movie-player handle, shared by the mwply
 * modules.  One handle is 0x690 bytes; the player pool (mwsfdsvr) carries a
 * slot per open stream.  Offsets come from the retail access patterns of the
 * units that share the object (mwsfdcre, mwsfdfrm, mwsfdsfx, ...); members
 * whose meaning is still unknown keep the `field_0x....` spelling with their
 * offset recorded.
 */

/* What the Sofdec headers of a concatenated stream say, one record per header
 * and eight kept (handle+0xE0); mwsffrm_CallbackAnalyzeSofdecHeader() fills
 * them, a frame selects one by the number of the header in front of it. */
typedef struct MwlSfdFrame {
    s32 state;             /* 0x00 1 = entry in use */
    s32 sfhNo;             /* 0x04 number of the header */
    s32 elemW;             /* 0x08 SFH_AnlyElemPicSz() */
    s32 elemH;             /* 0x0c */
    s32 picW;              /* 0x10 SFH_AnlyFtrNetWidth(), 0 = not given */
    s32 picH;              /* 0x14 SFH_AnlyFtrNetHeight() */
    s32 colAdj;            /* 0x18 column adjustment supported */
    s32 colAdjFile;        /* 0x1c column adjustment of the file */
    s32 maxFrmNum;         /* 0x20 -1 = not given */
    s32 fxType;            /* 0x24 FX conversion type (mwPlyFxCnvFrm*) */
    s32 bitRate;           /* 0x28 */
    s32 maxPicSiz;         /* 0x2c */
    s64 diffTime;          /* 0x30 */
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
    u8* picUsr;             /* 0x4c user data of the picture */
    s32 picUsrSiz;          /* 0x50 its size */
    s32 field_0x54;         /* 0x54 */
    s32 colAdjType;         /* 0x58 6 = whole file, 2 = this frame, 1 = none */
    s32 zmin;               /* 0x5c MWSFD_GetZfrmRange() */
    s32 zmax;               /* 0x60 */
    u8  field_0x64[0x04];   /* 0x64 */
    u8  field_0x68[0x38];   /* 0x68..0x9f */
    char* sudDat;           /* 0xa0 SUD data pointer */
    s32 sudLen;             /* 0xa4 SUD data size */
} MwlSfdFrmInf;             /* 0xa8 */

/* One 16-byte entry in the 32-slot stream description table at handle+0x2A4:
 * whether the stream is present and what its header entry says. */
typedef struct MwsfSndInf {
    s32 used;       /* 0x00 1 = stream in use */
    s32 codec;      /* 0x04 1-5, from SFH_AnlyElemCodecAud() */
    s32 chNum;      /* 0x08 channels */
    s32 smpHz;      /* 0x0c sampling rate */
} MwsfSndInf;       /* 0x10 */

/* A sub stream type: sound played by a decoder of its own next to the one of
 * SFD.  Both the module registered in mwsstmng[] and the one an MwsfSstHn
 * points to use this table, mwsfdsst reads slots 0x04-0x10 of the first and
 * 0x14-0x34 of the second. */
typedef struct MwsfSstIf {
    void (*field_0x00)(void);                     /* 0x00 */
    void (*Finish)(const struct MwsfSstIf* sif);  /* 0x04 */
    void (*field_0x08)(void);                     /* 0x08 */
    void (*field_0x0c)(void);                     /* 0x0c */
    void (*Destroy)(void* hn);                    /* 0x10 */
    void (*StartSj)(void* hn, SJ sj);             /* 0x14 */
    void (*Stop)(void* hn);                       /* 0x18 */
    s32 (*GetStat)(void* hn);                     /* 0x1c */
    void (*field_0x20)(void);                     /* 0x20 */
    void (*Pause)(void* hn, s32 sw);              /* 0x24 */
    void (*SetOutVol)(void* hn, s32 vol);         /* 0x28 */
    s32 (*GetOutVol)(void* hn);                   /* 0x2c */
    void (*SetLnkSw)(void* hn, s32 sw);           /* 0x30 */
    void (*field_0x34)(void* hn);                 /* 0x34 MWSST_Create() */
} MwsfSstIf;                /* 0x38 */

/* One of the two sub streams of a player */
typedef struct MwsfSstHn {
    s32 state;              /* 0x00 1 = in use */
    s32 type;               /* 0x04 mwsstmng[] index */
    const MwsfSstIf* sif;   /* 0x08 */
    u8 field_0x0c[0x08];    /* 0x0c */
    SJ sj;                  /* 0x14 stream joint SFD puts the sound into */
    s32 enable;             /* 0x18 1 = channel selection valid */
    s32 ch;                 /* 0x1c selected channel */
    s32 outCh;              /* 0x20 channel routed to sj, -1 = none */
    void* hn;               /* 0x24 handle of the decoder */
} MwsfSstHn;                /* 0x28 */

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
    ADXSTM* stm;            /* 0x05c */
    u8* field_0x60;         /* 0x060 Sofdec header of the stream */
    LSC* lsc;               /* 0x064 */
    s32 compoMode;          /* 0x068 composition mode, 0 = take it from the stream */
    s32 curCompoMode;       /* 0x06c the one in use */
    u32 field_0x70;         /* 0x070 */
    u32 field_0x74;         /* 0x074 */
    s32 sleepFlg;           /* 0x078 1 = mwlSfdSleepDecSvr() waits for the server */
    s32 mwplySvrFlg;        /* 0x07c 1 = the server runs this player */
    s32 sfdSvrFlg;          /* 0x080 1 = in SFD_ExecOne() */
    u32 field_0x84;         /* 0x084 */
    s32 videoSw;            /* 0x088 */
    s32 audioSw;            /* 0x08c */
    s8 linkSw;              /* 0x090 1 = stream is followed by another, mwPlyLinkStm() */
    s8 linkEnd;             /* 0x091 1 = linkSw was cleared, end the supply after the last one */
    s8 pause;               /* 0x092 */
    s8 field_0x93;          /* 0x093 */
    s32 entryNum;           /* 0x094 files given to mwPlyEntryFname() */
    SfdFrmInfo* curFrm;     /* 0x098 frame the application has */
    s32 getFrmCnt;          /* 0x09c frames given to it */
    s32 relFrmCnt;          /* 0x0a0 frames it gave back */
    s32 skipFrmCnt;         /* 0x0a4 frames mwPlyGetCurFrm() passed over */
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
    s32 sfhCnt;             /* 0x0d4 Sofdec headers seen */
    s32 frmIdx;             /* 0x0d8 index of the frame being converted */
    s32 sfhWrIdx;           /* 0x0dc frmFx entry the next header goes to */
    MwlSfdFrame frmFx[8];   /* 0x0e0 header records */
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
    char* fname;            /* 0x4e8 name of the file played */
    s32 fnameSiz;           /* 0x4ec size of its buffer */
    s32 startReq;           /* 0x4f0 1 = the server has to start reading the file */
    void* fileDir;          /* 0x4f4 part of the file to play, see ADXSTM_BindFileNw() */
    s32 fileOfst;           /* 0x4f8 */
    s32 fileNsct;           /* 0x4fc */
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
    SJCK uniCk;             /* 0x530 chunk taken from it */
    s32 uniCkFlg;           /* 0x538 1 = uniCk has to be put back */
    s32 uniCkNum;           /* 0x53c chunks waiting to be read */
    u8* heapTop;            /* 0x540 prm.work, cut up by criware_803A0BA8() */
    s32 heapSiz;            /* 0x544 its size */
    u8* heapPos;            /* 0x548 first free byte */
    u32 heapUsed;           /* 0x54c bytes handed out */
    u8 pad_0x550[0x04];     /* 0x550..0x553 */
    s32 mallocNum;          /* 0x554 blocks allocated by criware_803A3AE4() */
    u8* mallocAdr[32];      /* 0x558 */
    MwsfSstHn sst[2];       /* 0x5d8 stereo stream sub-objects */
    u8 field_0x628[0x08];   /* 0x628 */
    s32 field_0x630;        /* 0x630 */
    s32* skg;               /* 0x634 key generator work, its first word is the used flag */
    s32 frmApi;             /* 0x638 frame functions in use, 1 = get/rel current frame */
    s32 lpSw;               /* 0x63c 1 = mwPlyExecInfiniteLoopHandle() watches the player */
    s32 lpStart;            /* 0x640 1 = started by one of the loop functions */
    s32 lpRestart;          /* 0x644 1 = being started again by the handler */
    s32 lpType;             /* 0x648 MWSFD_LP_* */
    s32 lpStat;             /* 0x64c 0-4 */
    s32 lpPid;              /* 0x650 AFS partition */
    s32 lpFid;              /* 0x654 AFS file */
    s32 lpOfst;             /* 0x658 file range */
    s32 lpNsct;             /* 0x65c */
    s32 lpTime;             /* 0x660 playback time at which the loop is released */
    s32 lpCnt;              /* 0x664 */
    u32 field_0x668;        /* 0x668 */
    s32 cycleFrmOut;        /* 0x66c 1 = MWSFSET_ExecSetCyclicFrameOutput() has work */
    u32 field_0x670;        /* 0x670 */
    u32 field_0x674;        /* 0x674 */
    s32 stopReq;            /* 0x678 1 = mwPlyRequestStop() was called */
    void* startObj;         /* 0x67c */
    void (*startFn)(void* obj); /* 0x680 called when playback starts */
    s32 field_0x684;        /* 0x684 copied picture width */
    s32 field_0x688;        /* 0x688 frame count */
    s32 field_0x68c;        /* 0x68c computed frame duration */
} MWSFDPLY;             /* 0x690 */

/* MWSFDPLY.lpType */
#define MWSFD_LP_FNAME 1
#define MWSFD_LP_AFS   2
#define MWSFD_LP_RANGE 3

/* MWSFDPLY.stat, mwPlyGetStat() */
#define MWSFD_STAT_STOP 0
#define MWSFD_STAT_PREP 1
#define MWSFD_STAT_PLAYING 2
#define MWSFD_STAT_PLAYEND 3
#define MWSFD_STAT_ERROR 4

/* Library work area returned by MWSFLIB_GetLibWorkPtr() */
typedef struct MWSFDLibWork {
    u8 field_0x00[0x04];     /* 0x00 */
    f32 fps;                 /* 0x04 vertical sync rate */
    s32 dispCycle;           /* 0x08 vertical syncs per server call */
    s32 dispLatency;         /* 0x0c */
    s32 decSvr;              /* 0x10 1 = decode in the main server, 0 = in the idle one */
    u8 field_0x14[0x24 - 0x14];
    s32 sleepFlg;            /* 0x24 1 = the server leaves the players alone */
    void* (*mallocFn)(void* obj, s32 size); /* 0x28 mwPlySetMallocFunc() */
    void (*freeFn)(void* obj, void* ptr);   /* 0x2c */
    void* mallocObj;         /* 0x30 */
    u8 field_0x34[0x04];     /* 0x34 */
    s32 usePicUsr;           /* 0x38 */
    s32 pauseBdr;            /* 0x3c */
    void (*preFn)(void* obj);  /* 0x40 called before the players are served */
    void* preObj;            /* 0x44 */
    void (*postFn)(void* obj); /* 0x48 called afterwards */
    void* postObj;           /* 0x4c */
    void (*idleFn)(void* obj); /* 0x50 called when no player had work */
    void* idleObj;           /* 0x54 */
    s32 mwsfdSvrFlg;         /* 0x58 taken while the players are served */
    s32 vsyncFlg;            /* 0x5c taken by the vsync server */
    u8 field_0x60[0x68 - 0x60];
    s32 errCode;             /* 0x68 */
    u8 field_0x6c[0x04];     /* 0x6c */
    MWSFDPLY ply[8];         /* 0x70 the players */
    s32 prohibitSvr;         /* 0x34f0 1 = the servers do nothing */
    s32 numPly;              /* 0x34f4 players created */
} MWSFDLibWork;              /* 0x34f8 */

/* Parameters of mwPlyInitSfdFx() */
typedef struct MwsfdInitPrm {
    f32 fps;                 /* 0x00 vertical sync rate */
    s32 dispCycle;           /* 0x04 */
    s32 dispLatency;         /* 0x08 */
    s32 decSvr;              /* 0x0c 1 = decode in the main server, 0 = in the idle one */
    u32 field_0x10;          /* 0x10 */
    u32 field_0x14;          /* 0x14 */
    u32 field_0x18;          /* 0x18 */
    u32 field_0x1c;          /* 0x1c */
} MwsfdInitPrm;              /* 0x20 */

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

/* mwsfdcre.c */
void MWSFCRE_SetSupplySj(MWSFDPLY* self);
s32 MWSFCRE_ResetSfdHn(MWSFDPLY* self);

/* mwsfdply.c */
s32 mwPlySfdStart(MWSFDPLY* self);
void mwPlyTermSupply(MWSFDPLY* self);
void mw_sfd_start_ex(MWSFDPLY* self);
void mwPlyStartFname(MWSFDPLY* self, const char* fname);
void mwPlyStartSj(MWSFDPLY* self, SJ sj);
void mwSfdStopDec(MWSFDPLY* self);
void mwPlyStop(MWSFDPLY* self);
void mwPlyPause(MWSFDPLY* self, s32 sw);
void MWSFPLY_SetFlowLimit(MWSFDPLY* self);
void mwPlyChkSupply(MWSFDPLY* self);
void MWSFPLY_RecordFname(MWSFDPLY* self, const char* fname);
void mwPlyRequestStop(MWSFDPLY* self);
s32 MWSFD_IsEndPrepareStop(MWSFDPLY* self);

/* mwsfdsl.c */
void mwPlyEntryFname(MWSFDPLY* self, char* fname);
void mwPlyStartSeamless(MWSFDPLY* self);
void mwPlySetSeamlessLp(MWSFDPLY* self, s32 flg);
void mwPlyStartFnameLp(MWSFDPLY* self, char* fname);
void mwPlyReleaseLp(MWSFDPLY* self);
void mwPlyReleaseSeamless(MWSFDPLY* self);
void mwPlyEntryAfs(MWSFDPLY* self, s32 pid, s32 fid);
void mwPlyStartAfsLp(MWSFDPLY* self, s32 pid, s32 fid);
void mwPlyEntryFnameRange(MWSFDPLY* self, char* fname, s32 ofst, s32 nsct);
void mwPlyStartFnameRangeLp(MWSFDPLY* self, char* fname, s32 ofst, s32 nsct);
s32 MWSFLSC_IsFsStatErr(LSC* lsc);
void MWSFLSC_SetFlowLimit(MWSFDPLY* self, s32 min);
void MWSFLSC_Pause(MWSFDPLY* self, s32 sw);
void mwPlyLinkStm(MWSFDPLY* self, s32 sw);
void mwPlyExecInfiniteLoopHandle(MWSFDPLY* self);

/* mwsfdset.c */
void MWSFD_SetAudioSw(MWSFDPLY* self, s32 sw);
void MWSFD_SetVideoSw(MWSFDPLY* self, s32 sw);
SfdHandle* mwPlyGetSfdHn(MWSFDPLY* self);
s32 MWSFD_SetCond(MWSFDPLY* self, s32 id, s32 val);
s32 MWSFD_GetCond(MWSFDPLY* self, s32 id, s32* val);
ADXSTM* MWSFD_GetStmHn(MWSFDPLY* self);
void MWSFD_SetFlowLimit(MWSFDPLY* self, s32 min, s32 max);
s32 MWSFD_IsEnableHndl(MWSFDPLY* self);
s32 mwPlyGetStat(MWSFDPLY* self);
s32 mwPlyGetRareStat(MWSFDPLY* self);
void MWSFSET_ExecSetCyclicFrameOutput(MWSFDPLY* self);
void mwPlyGetTime(MWSFDPLY* self, s32* ncount, s32* tscale);
void mwPlySetOutVol(MWSFDPLY* self, s32 vol);
s32 mwPlyGetOutVol(MWSFDPLY* self);
s32 criware_803A2258(MWSFDPLY* self);

/* mwsfdfrm.c */
void MWSFFRM_InitSfhInfTable(MWSFDPLY* self);
void MWSFFRM_SetShfCbFn(MWSFDPLY* self);
s32 mwPlyGetTotalFrmNum(MWSFDPLY* self);

/* mwsfdrna.c */
void MWSFRNA_SetOutVol(MWSFDPLY* self, s32 vol);
s32 MWSFRNA_GetOutVol(MWSFDPLY* self);

/* mwsfdsee.c */
void MWSFSEE_StartFnameSub1(MWSFDPLY* self, s32 ofst, s32 nsct);
void MWSFSEE_StartFnameSub2(MWSFDPLY* self, s32 ofst, s32 nsct);

/* mwsfdsfx.c */
struct SFXStmInf;
void MWSFD_CnvFrmInfToSfx(MWSFDPLY* self, MwlSfdFrmInf* frm, struct SFXStmInf* inf);
void MWSFSFX_Init(void);
s32 mwPlyFxGetCompoMode(MWSFDPLY* self);
int MWSFD_GetFxType(MWSFDPLY* self, int frmNo);
int MWSFD_IsColAdjFrame(MWSFDPLY* self, MwlSfdFrmInf* frm);
int MWSFD_IsColAdjFile(MWSFDPLY* self, int frmNo);
void MWSFD_GetZfrmRange(MWSFDPLY* self, MwlSfdFrmInf* frm, s32* zmin, s32* zmax);

/* mwsfdtag */
void MWSFTAG_UpdateTagInf(MWSFDPLY* self);
void MWSFTAG_ResetAinfSj(MWSFDPLY* self);
s32 MWSFTAG_SetAinfSj(MWSFDPLY* self);
void MWSFTAG_InitTagInf(MWSFDPLY* self);

/* mwsfdsst.c */
void MWSFD_SetSstCh(MWSFDPLY* self, s32 idx, s32 ch);
void criware_803A326C(MWSFDPLY* self, s32 idx);
void* mwPlyGetSstCoreHnByIdx(MWSFDPLY* self, s32 idx);
void MWSST_StartSj(MwsfSstHn* sst);
void MWSST_Stop(MwsfSstHn* sst);
s32 MWSST_GetStat(MwsfSstHn* sst);
void MWSST_GetTime(MwsfSstHn* sst, s32 sw);
void MWSST_SetOutVol(MwsfSstHn* sst, s32 vol);
s32 MWSST_GetOutVol(MwsfSstHn* sst);
void MWSST_SetLnkSw(MwsfSstHn* sst, s32 sw);
void MWSST_Create(MwsfSstHn* sst);
void MWSST_Reset(MWSFDPLY* self, s32 idx);
void MWSST_Destroy(MwsfSstHn* sst);

/* mwsfdsvr.c */
void MWSFSVR_SetMwsfdSvrFlg(s32 flg);
void MWSFSVR_SetHnMwplySvrFlg(MWSFDPLY* self, s32 flg);
void MWSFSVR_SetHnSfdSvrFlg(MWSFDPLY* self, s32 flg);
s32 MWSFSVR_IsSvrBdrHndl(MWSFDPLY* self);
void mwlSfdSleepDecSvr(MWSFDPLY* self);
void MWSFD_RequestStopRead(MWSFDPLY* self);
s32 MWSFD_IsFsBdr(MWSFDPLY* self);
void MWSFD_SetProhibitServer(s32 sw);
s32 MWSFSVR_VsyncThrdProc(void* obj);
s32 MWSFSVR_MainThrdProc(void* obj);
s32 criware_803A2908(void* obj);

/* mwstm.c */
s32 MWSTM_SetTrSct(void);
s32 MWSTM_IsFsStatErr(ADXSTM* stm);
void MWSTM_SetFlowLimit(ADXSTM* stm, s32 min, s32 max);
s32 MWSTM_GetReadFlg(ADXSTM* stm);
ADXSTM* MWSTM_Create(SJ sj);
void MWSTM_Destroy(ADXSTM* stm);
void MWSTM_SetFileRange(ADXSTM* stm, const char* fname, void* dir, s32 ofst, s32 nsct);
s32 MWSTM_ReqStart(ADXSTM* stm);
void MWSTM_ReqStop(ADXSTM* stm);
s32 MWSTM_GetStat(ADXSTM* stm);

/* mwsfdlib.c */
void mwPlyInitSfdFx(MwsfdInitPrm* prm);
void MWSFLIB_SfdErrFunc(void* obj, s32 err);
extern s32 mwply_vsync_enabled;
MWSFDLibWork* MWSFLIB_GetLibWorkPtr(void);
s32 MWSFD_GetUsePicUsr(void);
s32 MWSFD_GetPauseBdr(void);
s32 MWSFLIB_SetErrCode(s32 code);
extern SfdTrcRec sTraceInitSfdFx;
extern SfdTrcRec sTraceCreateSofdec;
extern SfdTrcRec sTraceDestroy;
extern SfdTrcRec sTraceStartFname;
extern SfdTrcRec sTraceStartFnameLp;
extern SfdTrcRec sTraceReleaseLp;
extern SfdTrcRec sTraceEntryFname;
extern SfdTrcRec sTraceStartSeamless;
extern SfdTrcRec sTraceReleaseSeamless;
extern SfdTrcRec sTraceSetSeamlessLp;
extern SfdTrcRec sTraceStop;
extern SfdTrcRec sTraceRequestStop;
extern SfdTrcRec sTraceSvmError;
extern SfdTrcRec sTraceGotoIdleBorder;
extern SfdTrcRec mwply_svm_handle_block;
extern SfdTrcRec sTraceMainThrd;
extern SfdTrcRec sTraceIdleThrd;
extern SfdTrcRec sTraceDecodeServer;
extern SfdTrcRec sTraceExecSvrHndl;
extern SfdTrcRec mwsfdsvr_player_server_slot;

/* mwsfdsvm.c */
void MWSFSVM_Init(void);
void MWSFSVM_EntryIdVfunc(s32 no, s32 (*fn)(void* obj), void* obj, const char* name);
void MWSFSVM_EntryIdleFunc(s32 (*fn)(void* obj), void* obj, const char* name);
void MWSFSVM_EntryMainFunc(s32 (*fn)(void* obj), void* obj, const char* name);
s32 MWSFSVM_TestAndSet(s32* flg);
void MWSFSVM_Error(const char* msg, ...);
void MWSFSVM_GotoIdleBorder(void);

/* mwsfdrsc.c */
void mwPlySaveRsc(void);
void mwPlyRestoreRsc(void);

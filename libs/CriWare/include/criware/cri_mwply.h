#ifndef CRI_PUBLIC_MWPLY_H
#define CRI_PUBLIC_MWPLY_H

#include <types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* mwPly: the Sofdec movie player */

typedef struct MWSFDPLY MWSFDPLY;

/* mwPlyGetStat() */
#define MWSFD_STAT_STOP 0
#define MWSFD_STAT_PREP 1
#define MWSFD_STAT_PLAYING 2
#define MWSFD_STAT_PLAYEND 3
#define MWSFD_STAT_ERROR 4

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
    s32 useBufTime;         /* 0x38 nonzero: size the ring buffer by the time below */
    f32 bufTime;            /* 0x3c seconds of stream to buffer */
    s32 field_0x40;         /* 0x40 */
    s32 field_0x44;         /* 0x44 */
    s32 field_0x48;         /* 0x48 */
} MwsfdCrePrm;              /* 0x4c */

/* One converted frame-information record (0xA8 bytes).  mwsfdfrm builds it
 * from the SFD stream header (mwl_convFrmInfFromSFD) and hands it to the SFX
 * layer, which reads the frame slot at +0x38 and the SUD data pointer/size at
 * +0xA0/+0xA4. */
typedef struct MwlSfdFrmInf {
    u8* bufAdr;             /* 0x00 frame buffer */
    s32 frmNo;              /* 0x04 frame number, the same as concatFrmNo */
    s32 bufFmt;             /* 0x08 MwsfdBufFmt, 1-3 */
    s32 width;              /* 0x0c */
    s32 height;             /* 0x10 */
    s32 picWidth;           /* 0x14 picture size inside the coded frame */
    s32 picHeight;          /* 0x18 */
    s32 mbWidth;            /* 0x1c size in macroblocks */
    s32 mbHeight;           /* 0x20 */
    s32 picType;            /* 0x24 1 I, 2 P, 3 B, 4 D */
    s32 fps;                /* 0x28 frame rate * 1000 */
    s32 concatFrmNo;        /* 0x2c frame number over all joined streams */
    s32 concatTime;         /* 0x30 the time of that frame */
    s32 timeUnit;           /* 0x34 unit of the two times */
    s32 frmIdx;             /* 0x38 frame slot index */
    s32 dispFrmNo;          /* 0x3c frame number in this stream */
    s32 dispTime;           /* 0x40 the time of that frame */
    s32 numErr;             /* 0x44 decode errors in the picture */
    s32 numRcv;             /* 0x48 recoveries from errors in the picture */
    u8* picUsr;             /* 0x4c user data of the picture */
    s32 picUsrSiz;          /* 0x50 its size */
    s32 frmType;            /* 0x54 0 frame, 2 field picture (mwsffrm_DecideFrmType) */
    s32 colAdjType;         /* 0x58 6 = whole file, 2 = this frame, 1 = none */
    s32 zmin;               /* 0x5c MWSFD_GetZfrmRange() */
    s32 zmax;               /* 0x60 */
    u8  field_0x64[0x04];   /* 0x64 */
    u8  picAtr[0x38];       /* 0x68 to 0x9f: copy of SfdFrmInfo from 0x48 */
    char* sudDat;           /* 0xa0 SUD data pointer */
    s32 sudLen;             /* 0xa4 SUD data size */
} MwlSfdFrmInf;             /* 0xa8 */

void mwPlyInitSfdFx(MwsfdInitPrm* prm);
s32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm* prm);
MWSFDPLY* mwPlyCreateSofdec(MwsfdCrePrm* prm);
void mwPlyDestroy(MWSFDPLY* self);
void mwPlyStartFname(MWSFDPLY* self, const char* fname);
void mwPlyStop(MWSFDPLY* self);
void mwPlyPause(MWSFDPLY* self, s32 sw);
s32 mwPlyGetStat(MWSFDPLY* self);
void mwPlySetOutVol(MWSFDPLY* self, s32 vol);
s32 mwPlyGetOutVol(MWSFDPLY* self);
void mwPlyGetCurFrm(MWSFDPLY* self, MwlSfdFrmInf* frm);
void mwPlyRelCurFrm(MWSFDPLY* self);
void mwPlyFxSetOutBufPitchHeight(MWSFDPLY* self, u32 width, u32 height);
void mwPlyFxCnvFrmY84C44(MWSFDPLY* self, MwlSfdFrmInf* frm, u8* y, u8* c);

#ifdef __cplusplus
}
#endif
#endif

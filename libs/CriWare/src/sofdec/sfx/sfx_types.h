#pragma once

#include <types.h>
#include "libs/CriWare/src/adx/sj/sj.h"

/*
 * Types and entry points of the SFX library, which converts decoded Sofdec
 * frames into the texture formats of the hardware.
 */

struct SFXStmInf;
struct SFXCftBuf;
struct SFXCnvPara;

/* One plane of a picture handed to or produced by the pixel converters (CFT). */
typedef struct SFXCftPlane {
    u8* ptr;               /* 0x00 */
    s32 width;             /* 0x04 */
    s32 height;            /* 0x08 */
    s32 pitch;             /* 0x0c bytes per line */
} SFXCftPlane;             /* 0x10 */

typedef struct SFXCftBuf {
    s32 numPlane;          /* 0x00 */
    SFXCftPlane plane[6];  /* 0x04 */
} SFXCftBuf;               /* 0x64 */

/* One plane of a decoded frame */
typedef struct SFXStmPlane {
    u8* ptr;               /* 0x00 */
    s32 pitch;             /* 0x04 */
    s32 height;            /* 0x08 */
    s32 field_0x0c;        /* 0x0c */
} SFXStmPlane;             /* 0x10 */

/* Frame description built by MWSFD_CnvFrmInfToSfx() */
typedef struct SFXStmInf {
    s32 bufFmt;            /* 0x00 1 and 2: one plane, 3: planar YCbCr 4:2:0 */
    SFXStmPlane y;         /* 0x04 */
    SFXStmPlane cb;        /* 0x14 */
    SFXStmPlane cr;        /* 0x24 */
    SFXStmPlane field_0x34; /* 0x34 */
    s32 width;             /* 0x44 */
    s32 height;            /* 0x48 */
    s32 frmNo;             /* 0x4c frame number the Z range is looked up with */
    SJCK tag;              /* 0x50 SFX_GetTagInf() */
    s32 field_0x58;        /* 0x58 */
    s32 field_0x5c;        /* 0x5c */
    s32 picStruct;         /* 0x60 picture structure, 1-3 */
    s32 chromaFmt;         /* 0x64 chroma format, 1-3 */
    s32 field_0x68;        /* 0x68 */
    s32 field_0x6c;        /* 0x6c */
    s32 field_0x70;        /* 0x70 */
    s32 chromaPosX;        /* 0x74 chroma sample position, 0 or 1 */
    s32 chromaPosY;        /* 0x78 */
    s32 field_0x7c[3];     /* 0x7c */
    char* sudDat;          /* 0x88 user data of the stream */
    s32 sudLen;            /* 0x8c */
    s32 colAdj;            /* 0x90 MWSFD_IsColAdjFrame() */
    s32 fxType;            /* 0x94 MWSFD_GetFxType() */
} SFXStmInf;               /* 0x98 */

/* Alpha handle */
typedef struct SFXAlphaState {
    s32 used;              /* 0x00 */
    s32 needsUpdate;       /* 0x04 the luminance key table is out of date */
    s32 arg0;              /* 0x08 luminance key parameters */
    s32 arg1;              /* 0x0c */
    s32 arg2;              /* 0x10 */
    u8  alp0;              /* 0x14 alpha of each level of the 3-value modes */
    u8  alp1;              /* 0x15 */
    u8  alp2;              /* 0x16 */
    void (*makeLumiTable)(s32 arg0, s32 arg1, s32 arg2, u8* tbl); /* 0x18 */
    void (*makeAlp3110Table)(u8* tbl, s32 alp0, s32 alp1, s32 alp2); /* 0x1c */
    void (*makeAlp3211Table)(u8* tbl, s32 alp0, s32 alp1, s32 alp2); /* 0x20 */
} SFXAlphaState;           /* 0x24 */

/* Tag block found by SJ_SearchTag() */
typedef struct SFXTagInf {
    s32 valid;             /* 0x00 */
    SJCK ck;               /* 0x04 */
    s32 field_0x0c;        /* 0x0c */
} SFXTagInf;               /* 0x10 */

/* Z movie handle: turns the luminance of a frame into Z values */
typedef struct SFXZmvSlot {
    s32 used;              /* 0x00 */
    s32 zbit;              /* 0x04 16: 16-bit Z table, else 32-bit */
    SFXTagInf tag;         /* 0x08 the whole SFX information */
    SFXTagInf hdr;         /* 0x18 its ZMHDR block */
    SFXTagInf frm;         /* 0x28 its ZMVFRM block */
    s32 field_0x38;        /* 0x38 */
    f32 znear;             /* 0x3c */
    f32 zfar;              /* 0x40 */
    void (*makeTbl)(u32* org, void* tbl, f32 znear, f32 zfar); /* 0x44 */
    s32 field_0x48;        /* 0x48 */
} SFXZmvSlot;              /* 0x4c */

typedef struct SFXZmvGlobal {
    s32 count;             /* 0x000 handles in use */
    s32 projMode;          /* 0x004 1: Z is linear */
    s32 maxCount;          /* 0x008 */
    SFXZmvSlot slots[8];   /* 0x00c */
    s32 field_0x26c;       /* 0x26c */
} SFXZmvGlobal;            /* 0x270 */

/* Conversion handle, one per player */
typedef struct SFXHandle {
    volatile s32 used;     /* 0x00 */
    s32 compoMode;         /* 0x04 composition mode, 0 = take it from the stream */
    s32 outPitch;          /* 0x08 line pitch of the output buffer, 0 = unset */
    s32 outHeight;         /* 0x0c lines of the output buffer, 0 = unset */
    s32 unitWidth;         /* 0x10 */
    volatile s32 tagValid; /* 0x14 */
    SJCK tag;              /* 0x18 SFX_SetTagInf() */
    s32 field_0x20;        /* 0x20 */
    SFXZmvSlot* zmv;       /* 0x24 */
    s32 field_0x28;        /* 0x28 */
    s32 field_0x2c;        /* 0x2c */
    SFXAlphaState* alpha;  /* 0x30 */
    s32 tblType;           /* 0x34 table held by tbl[0], 0x64 = made by the user */
    u8* tbl[4];            /* 0x38 conversion tables, 0x400 bytes each, cut from the work area */
    s32 field_0x48[2];     /* 0x48 */
    u8* work;              /* 0x50 */
    s32 workSiz;           /* 0x54 */
    s32 splitField;        /* 0x58 0, 1 or -1 = take it from the stream */
    s32 progOut;           /* 0x5c */
    s32 field_0x60;        /* 0x60 */
    s32 cnvBottomUp;       /* 0x64 */
    void (*cnvFrm)(struct SFXCftBuf* src, struct SFXCftBuf* dst, struct SFXCnvPara* para);    /* 0x68 */
    void (*copyAlpha)(struct SFXCftBuf* src, struct SFXCftBuf* dst, struct SFXCnvPara* para); /* 0x6c */
    void (*makeColAdjTable)(u8* tbl);                                                       /* 0x70 */
    s32 bytePerPixelOut;   /* 0x74 */
    s32 field_0x78[10];    /* 0x78 */
} SFXHandle;               /* 0xa0 */

/* Options of the pixel converters */
typedef struct SFXCnvPara {
    u8* tbl;               /* 0x00 conversion table, NULL when unused */
    u8* work;              /* 0x04 */
    s32 field_0x08[4];     /* 0x08 */
    s32 outHeight;         /* 0x18 */
    s32 mergeField;        /* 0x1c 1: merge the two fields */
} SFXCnvPara;              /* 0x20 */

/* sfx_lib.c */
void SFX_Init(void);
void SFX_SetErrFn(void (*fn)(void* obj, const char* msg), void* obj);
SFXHandle* SFX_Create(u8* work, s32 workSiz);
void SFX_Destroy(SFXHandle* self);
void SFXLIB_Error(SFXHandle* self, SFXStmInf* inf, const char* msg);
s32 SFX_SetCcirFx(void);
s32 SFX_GetForceSplitField(void);

/* sfx_set.c */
void SFX_SetCompoMode(SFXHandle* self, s32 compoMode);
void SFX_SetOutBufSize(SFXHandle* self, s32 pitch, s32 height);
void SFX_SetUnitWidth(SFXHandle* self, s32 unitWidth);
void SFX_SetTagInf(SFXHandle* self, u8* data, s32 size);
void SFX_GetTagInf(SFXHandle* self, u8** data, s32* size);
void SFX_GetZfrmRange(SFXHandle* self, SFXStmInf* inf, s32* zmin, s32* zmax);
s32 SFX_GetSplitField(SFXHandle* self);
s32 SFX_GetProgOut(SFXHandle* self);
s32 SFX_GetCnvBottomUp(SFXHandle* self);
void SFX_ShiftYccPtrByPix(SFXStmInf* inf, s32 pixX, s32 pixY);

/* sfx_cnv.c */
void SFXCNV_MakeCcirFromY(u8* tbl);
void SFX_SetCnvFrmCbFunc(SFXHandle* self, void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para));
void SFX_SetCopyAlphaCbFunc(SFXHandle* self, void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para));
void SFX_SetMakeLumiTableCbFunc(SFXHandle* self, void (*fn)(s32 arg0, s32 arg1, s32 arg2, u8* tbl));
void SFX_SetMakeAlp3TableCbFunc(SFXHandle* self, void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2));
void SFX_SetMakeAlp3110TableCbFunc(SFXHandle* self, void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2));
void SFX_SetMakeColAdjTableCbFunc(SFXHandle* self, void (*fn)(u8* tbl));
void SFX_CnvFrmByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst);
void SFX_SetBytePerPixelOutBuf(SFXHandle* self, s32 num);
void SFX_Make2PlaneCftDstBuf(SFXHandle* self, SFXStmInf* inf, u8* buf0, u8* buf1, SFXCftBuf* dst,
                             s32 xOfs, s32 yOfs, s32 width, s32 height);
/* sfx_cnv_to_Y84C44.c */
void SFX_CnvFrmY84C44ByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst);

/* sfx_inf.c */
s32 SFXINF_GetStmInf(SFXStmInf* inf, const char* name);

/* sfx_alp.c */
void SFXA_Init(void);
SFXAlphaState* SFXA_Create(void);
void SFXA_Destroy(SFXAlphaState* self);
void SFXA_MakeAlpLumiTbl(SFXAlphaState* self, s32 frmNo, u8* tbl);
void SFXA_MakeAlp3110Tbl(SFXAlphaState* self, s32 frmNo, u8* tbl);
void SFXA_MakeAlp3211Tbl(SFXAlphaState* self, s32 frmNo, u8* tbl);
s32 SFXA_IsNeedUpdateLumiTbl(SFXAlphaState* self);

/* sfx_zmv.c */
void SFXZ_Init(void);
SFXZmvSlot* SFXZ_Create(void);
void SFXZ_Destroy(SFXZmvSlot* self);
void SFXZ_SetTagInf(SFXZmvSlot* self, u8* data, s32 size);
void SFXZ_GetZfrmRange(SFXZmvSlot* self, s32 frmNo, s32* zmin, s32* zmax);
void SFXZ_MakeCnvZTbl(SFXZmvSlot* self, s32 frmNo, u8* tbl);

/* sfx_sud.c, sud_lib.c */
void SFXSUD_Init(void);
s32 SUD_AnalyTypeCcs(const char* data, s32 size);
s32 SUD_AnalyTypeDivField(const char* data, s32 size);

/* cft */
void CFT_Init(void);
void CFT_Ycc420plnToY84C44(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para);

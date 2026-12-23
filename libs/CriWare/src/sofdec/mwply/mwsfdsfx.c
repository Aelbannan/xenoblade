// Conversion of decoded frames through SFX and the tag information.
// libs/CriWare/src/sofdec/mwply/mwsfdsfx.c

#include <harness_catalog.h>

#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

/* mwsfdcre.c, sfd_uo.c, sj_rbf.c */
void criware_803A09B4(MWSFDPLY* self);
s32 SFD_SetUsrSj(SfdHandle* self, s32 ch, SJ sj, void (*fn)(SfdHandle* self, s32 ch));

void mwsfsfx_SfxErrCbFn(void* obj, const char* msg);
void mwsfsfx_SetYcc420plnInfToSfx(MWSFDPLY* self, MwlSfdFrmInf* frm, SFXStmInf* inf);

void MWSFSFX_Init(void) {
    SFX_Init();
    SFX_SetErrFn(mwsfsfx_SfxErrCbFn, NULL);
}

void mwsfsfx_SfxErrCbFn(void* obj, const char* msg) {
    MWSFSVM_Error(msg);
}

int MWSFSFX_CalcHnWorkSiz(s32 width, s32 height) {
    return 0x301f;
}

SFXHandle* MWSFSFX_Create(u8* work, s32 workSiz, s32 width, s32 height) {
    return SFX_Create(work, workSiz);
}

void MWSFSFX_Destroy(SFXHandle* sfx) {
    SFX_Destroy(sfx);
}

static s32 mwsfsfx_CnvBufFmt(s32 bufFmt) {
    s32 fmt;

    switch (bufFmt) {
    case 1:
        fmt = 1;
        break;
    case 2:
        fmt = 2;
        break;
    case 3:
        fmt = 3;
        break;
    default:
        MWSFSVM_Error("E201184 MwsfdBufFmt value is invalid.");
        fmt = 3;
        break;
    }
    return fmt;
}

static s32 mwsfsfx_CnvPicStruct(s32 picStruct) {
    s32 ret = 3;

    switch (picStruct) {
    case 1:
        ret = 1;
        break;
    case 2:
        ret = 2;
        break;
    case 3:
        ret = 3;
        break;
    default:
        MWSFSVM_Error("E301272 picture_structure is invalid.");
        break;
    }
    return ret;
}

static s32 mwsfsfx_CnvChromaFmt(s32 chromaFmt) {
    s32 ret = 1;

    switch (chromaFmt) {
    case 1:
        ret = 1;
        break;
    case 2:
        ret = 2;
        break;
    case 3:
        ret = 3;
        break;
    default:
        MWSFSVM_Error("E301273 chroma_format is invalid.");
        break;
    }
    return ret;
}

static s32 mwsfsfx_CnvChromaPos(s32 chromaPos) {
    s32 ret = 1;

    switch (chromaPos) {
    case 0:
        ret = 0;
        break;
    case 1:
        ret = 1;
        break;
    default:
        MWSFSVM_Error("E301274 chromapos is invalid.");
        break;
    }
    return ret;
}

static s32 mwsfsfx_GetColAdj(MWSFDPLY* self, s32 frmNo) {
    MwlSfdFrame* entry = &self->frmFx[frmNo % 8];

    if (entry->state != 1) {
        return 0;
    }
    return entry->colAdj;
}

static s32 mwsfsfx_IsColAdjFrame(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    s32 ret = mwsfsfx_GetColAdj(self, frm->field_0x38) == 1;

    if (frm->sudDat != NULL) {
        ret = SUD_AnalyTypeCcs(frm->sudDat, frm->sudLen) == 1;
    }
    return ret;
}

static s32 mwsfsfx_GetFxType(MWSFDPLY* self, s32 frmNo) {
    MwlSfdFrame* entry = &self->frmFx[frmNo % 8];

    if (entry->state != 1) {
        return 0x11;
    }
    return entry->fxType;
}

static s32* mwsfsfx_SetCurCompoMode(MWSFDPLY* self, s32 fxType) {
    if (fxType != -1) {
        self->curCompoMode = fxType;
        return &self->curCompoMode;
    }
    self->curCompoMode = 0x11;
    return &self->curCompoMode;
}

/* The composition mode to use for the frame */
static s32 mwsfsfx_GetCompoMode(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    s32 compoMode = self->compoMode;

    if (compoMode == 0) {
        compoMode = *mwsfsfx_SetCurCompoMode(self, mwsfsfx_GetFxType(self, frm->field_0x38));
    }
    return compoMode;
}

/* Attributes of the pictures, from the sequence header */
static void mwsfsfx_SetPicInf(MWSFDPLY* self, SFXStmInf* inf) {
    inf->picStruct = mwsfsfx_CnvPicStruct(self->picStruct);
    inf->chromaFmt = mwsfsfx_CnvChromaFmt(self->chromaFmt);
    inf->field_0x68 = self->field_0xb0;
    inf->field_0x6c = self->field_0xb4;
    inf->field_0x70 = self->field_0xb8;
    inf->chromaPosX = mwsfsfx_CnvChromaPos(self->chromaPosX);
    inf->chromaPosY = mwsfsfx_CnvChromaPos(self->chromaPosY);
}

/* User data of the frame and what it says about its colours */
static void mwsfsfx_SetColInf(MWSFDPLY* self, MwlSfdFrmInf* frm, SFXStmInf* inf) {
    inf->sudDat = frm->sudDat;
    inf->sudLen = frm->sudLen;
    inf->colAdj = mwsfsfx_IsColAdjFrame(self, frm);
    inf->fxType = mwsfsfx_GetFxType(self, frm->field_0x38);
}

/* Describes the frame frm to the SFX library */
void MWSFD_CnvFrmInfToSfx(MWSFDPLY* self, MwlSfdFrmInf* frm, SFXStmInf* inf) {
    s32 tagSize;
    u8* tagData;

    memset(inf, 0, sizeof(*inf));
    inf->bufFmt = mwsfsfx_CnvBufFmt(frm->bufFmt);
    mwsfsfx_SetYcc420plnInfToSfx(self, frm, inf);
    inf->frmNo = frm->field_0x3c;
    SFX_GetTagInf(self->sfx, &tagData, &tagSize);
    inf->tag.data = tagData;
    inf->tag.len = tagSize;
    inf->field_0x58 = 0;
    inf->field_0x5c = 0;
    mwsfsfx_SetPicInf(self, inf);
    mwsfsfx_SetColInf(self, frm, inf);
    SFX_SetCompoMode(self->sfx, mwsfsfx_GetCompoMode(self, frm));
}

// name-guess: pool text "E2011911 mwPlyFxCnvFrmZ16: ..." names this API.
void mwPlyFxCnvFrmZ16(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    SFXStmInf inf;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011911 mwPlyFxCnvFrmZ16: handle is invalid.");
        return;
    }
    if (frm == NULL) {
        MWSFSVM_Error("E2011912 mwPlyFxCnvFrmZ16: getfrm is failed.");
        return;
    }
    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
}

// name-guess: pool text "E2011913 mwPlyFxCnvFrmZ32: ..." names this API.
void mwPlyFxCnvFrmZ32(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    SFXStmInf inf;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011913 mwPlyFxCnvFrmZ32: handle is invalid.");
        return;
    }
    if (frm == NULL) {
        MWSFSVM_Error("E2011914 mwPlyFxCnvFrmZ32: getfrm is failed.");
        return;
    }
    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
}

// name-guess: pool text "E201214 mwPlyFxSetCompoMode: ..." names this API.
void mwPlyFxSetCompoMode(MWSFDPLY* self, s32 mode) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E201214 mwPlyFxSetCompoMode: handle is invalid.");
        return;
    }
    if (mode == 2) {
        MWSFSVM_Error("E204011 mwPlyFxSetCompoMode: COMPO_Z needs setting in MWPLY Creation.");
    }
    if (mode == 3) {
        MWSFSVM_Error("E204012 mwPlyFxSetCompoMode: COMPO_AUTO needs setting in MWPLY Creation.");
    }
    self->compoMode = mode;
}

int MWSFD_IsColAdjFrame(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    return mwsfsfx_IsColAdjFrame(self, frm);
}

int MWSFD_IsColAdjFile(MWSFDPLY* self, int frmNo) {
    MwlSfdFrame* entry = &self->frmFx[frmNo % 8];

    if (entry->state != 1) {
        return 0;
    }
    return entry->colAdjFile;
}

int MWSFD_GetFxType(MWSFDPLY* self, int frmNo) {
    return mwsfsfx_GetFxType(self, frmNo);
}

/* mwsfdfrm.c */
void mwPlyCalcYccPlane(u8* bufAdr, s32 width, s32 height, MwsfdYccPlane* out);

void mwsfsfx_SetYcc420plnInfToSfx(MWSFDPLY* self, MwlSfdFrmInf* frm, SFXStmInf* inf) {
    s32 width = frm->width;
    s32 height = frm->height;

    inf->height = height;
    inf->width = width;
    if (frm->bufFmt != 3) {
        inf->y.ptr = frm->bufAdr;
        inf->y.pitch = width;
        inf->y.height = height;
    } else {
        MwsfdYccPlane plane;
        u8* ptr;
        u8* cbptr;
        s32 pitch;
        s32 cbpitch;

        mwPlyCalcYccPlane(frm->bufAdr, width, height, &plane);
        pitch = plane.ypitch;
        ptr = plane.y;
        inf->y.ptr = ptr;
        inf->y.pitch = pitch;
        inf->y.height = height;
        cbptr = plane.cb;
        cbpitch = plane.cbpitch;
        inf->cb.pitch = cbpitch;
        inf->cb.ptr = cbptr;
        inf->cb.height = height / 2;
        pitch = plane.crpitch;
        ptr = plane.cr;
        inf->cr.ptr = ptr;
        inf->cr.pitch = pitch;
        inf->cr.height = height / 2;
    }
}

void MWSFSFX_SetCompoMode(MWSFDPLY* self, s32 compoMode) {
    SFX_SetCompoMode(self->sfx, compoMode);
}


s32 mwPlyFxGetCompoMode(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011915 mwPlyFxGetCompoMode: handle is invalid.");
        return 0;
    }
    return self->compoMode;
}

void mwPlyFxSetOutBufPitchHeight(MWSFDPLY *self, u32 width, u32 height) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E306091 MWSFSFX_SetOutBufSize: handle is invalid.");
        return;
    }
    SFXHandle* sfx = self->sfx;
    SFX_SetOutBufSize(sfx, width, height);
    SFX_SetUnitWidth(sfx, 0);
}

// name-guess: the pool text "E307092 mwPlyFxGetOutBufPitchHeight: ..." names this API.
void mwPlyFxGetOutBufPitchHeight(MWSFDPLY* self, u32* width, u32* height) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E307092 mwPlyFxGetOutBufPitchHeight: handle is invalid.");
        return;
    }
    *width = self->prm.maxBps;
    *height = self->prm.width;
}

// name-guess: the pool text "E2011918 mwPlyFxSetOutZscale: ..." names this API.
void mwPlyFxSetOutZscale(MWSFDPLY* self, u32 scale) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011918 mwPlyFxSetOutZscale: handle is invalid.");
        return;
    }
    self->curCompoMode = scale;
}

// name-guess: the pool text "E2011919 mwPlyFxGetOutZscale: ..." names this API.
u32 mwPlyFxGetOutZscale(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011919 mwPlyFxGetOutZscale: handle is invalid.");
        return 0;
    }
    return self->curCompoMode;
}

// name-guess: the pool text "E2011920 mwPlyFxSetOutZoffset: ..." names this API.
void mwPlyFxSetOutZoffset(MWSFDPLY* self, u32 offset) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011920 mwPlyFxSetOutZoffset: handle is invalid.");
        return;
    }
    self->field_0x70 = offset;
}

// name-guess: the pool text "E2011921 mwPlyFxGetOutZoffset: ..." names this API.
u32 mwPlyFxGetOutZoffset(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E2011921 mwPlyFxGetOutZoffset: handle is invalid.");
        return 0;
    }
    return self->field_0x70;
}

int MWSFTAG_IsUseAinfSj(MwsfdCrePrm* prm) {
    s32 compoMode = prm->compoMode;

    if (compoMode == 0 || compoMode == 0x101) {
        return 1;
    }
    return 0;
}


SJ MWSFTAG_CreateAinfSj(MWSFDPLY* self) {
    SJ sj;

    if (MWSFTAG_IsUseAinfSj(&self->prm) != 1) {
        return NULL;
    }
    sj = SJRBF_Create(self->ainfBuf, self->ainfBufSize, 0);
    if (sj == NULL) {
        MWSFSVM_Error("E201211 mwPlyCreate: can't create AddInfSJ");
        criware_803A09B4(self);
        return NULL;
    }
    return sj;
}

void MWSFTAG_DestroyAinfSj(MWSFDPLY* self) {
    SJ sj = self->ainfSj;

    if (sj != NULL) {
        sj->vtbl->Destroy(sj);
    }
}

/* Formats without a Sofdec system header carry no added information */
static s32 mwsftag_IsVideoOnly(MWSFDPLY* self) {
    if (self->prm.fmt == 2 || self->prm.fmt == 6 || self->prm.fmt == 8 || self->prm.fmt == 0xa) {
        return 1;
    }
    return 0;
}

s32 MWSFTAG_SetAinfSj(MWSFDPLY* self) {
    if (mwsftag_IsVideoOnly(self) == 1) {
        return 0;
    }
    if (self->ainfSj == NULL) {
        return 0;
    }
    return (SFD_SetUsrSj(self->sfd, 2, self->ainfSj, NULL) != 0) ? -1 : 0;
}

void MWSFTAG_InitTagInf(MWSFDPLY* self) {
    self->tagValid = 0;
    self->tag.data = NULL;
    self->tag.len = 0;
    self->tagState = -1;
}

void MWSFTAG_ResetAinfSj(MWSFDPLY* self) {
    SJ sj = self->ainfSj;

    if (sj != NULL) {
        sj->vtbl->Reset(sj);
    }
}


void mwsftag_GetAinfFromSj(MWSFDPLY* self);

void MWSFTAG_UpdateTagInf(MWSFDPLY* self) {
    SFXHandle* sfx;
    u8* data;
    SJCK tag;
    SJCK ck;

    if (self->ainfSj == NULL) {
        return;
    }
    mwsftag_GetAinfFromSj(self);
    sfx = self->sfx;
    data = self->tag.data;
    if (data == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    ck.data = data;
    ck.len = self->tag.len;
    if (SJ_SearchTag(&ck, "SFXINFS", "SFXINFE", &tag) == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
    } else {
        SFX_SetTagInf(sfx, tag.data, tag.len);
    }
}

static void mwsftag_SetTag(MWSFDPLY* self, u8* data, s32 size) {
    self->tag.data = data;
    self->tag.len = size;
    self->tagValid = 1;
}

/* Looks for the CRITAGS block in the added information received so far */
void mwsftag_GetAinfFromSj(MWSFDPLY* self) {
    SJ sj = self->ainfSj;
    SJCK src;
    SJCK tag;
    SJCK ck;
    s32 len = sj->vtbl->GetNumData(sj, SJ_DATA);

    if (len == 0) {
        mwsftag_SetTag(self, NULL, 0);
        return;
    }
    src.data = self->ainfBuf;
    src.len = len;
    if (SJ_SearchTag(&src, "CRITAGS", "CRITAGE", &tag) == 0) {
        mwsftag_SetTag(self, NULL, 0);
        return;
    }
    if (self->tagBuf != NULL) {
        memcpy(self->tagBuf, tag.data, tag.len);
        self->tag.data = self->tagBuf;
        self->tag.len = tag.len;
        self->tagValid = 1;
        sj->vtbl->GetChunk(sj, SJ_DATA, 0x7fffffff, &ck);
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
        sj->vtbl->Reset(sj);
    } else {
        self->tag.data = tag.data;
        self->tag.len = tag.len;
        self->tagValid = 1;
        if (mwsftag_IsVideoOnly(self) != 1 && self->ainfSj != NULL) {
            SFD_SetUsrSj(self->sfd, 2, NULL, NULL);
        }
    }
}


// name-guess: the pool text "W2121001 mwPlyAttachAddInfBuf(): ..." names this API.
void mwPlyAttachAddInfBuf(MWSFDPLY* self, void* buf, u32 size) {
    if (size < self->ainfBufSize) {
        MWSFSVM_Error("W2121001 mwPlyAttachAddInfBuf(): bufsize is short.");
        return;
    }
    self->ainfBuf = buf;
    self->ainfBufSize = size;
}

// name-guess: the pool texts "E202283/E202284 MWSFD_MakeTblZ16: ..." name this API.
void MWSFD_MakeTblZ16(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    SFXStmInf inf;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E202283 MWSFD_MakeTblZ16: handle is invalid.");
        return;
    }
    if (frm == NULL) {
        MWSFSVM_Error("E202284 MWSFD_MakeTblZ16: getfrm is failed.");
        return;
    }
    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
}

// name-guess: the pool texts "E202285/E202286 MWSFD_MakeTblZ32: ..." name this API.
void MWSFD_MakeTblZ32(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    SFXStmInf inf;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E202285 MWSFD_MakeTblZ32: handle is invalid.");
        return;
    }
    if (frm == NULL) {
        MWSFSVM_Error("E202286 MWSFD_MakeTblZ32: getfrm is failed.");
        return;
    }
    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
}

// name-guess: the pool text "E404010 mwPlySetCnvBottomUp: ..." names this API.
void mwPlySetCnvBottomUp(MWSFDPLY* self, u32 enable) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E404010 mwPlySetCnvBottomUp: handle is invalid.");
        return;
    }
    self->field_0x74 = enable;
}

// name-guess: the pool text "E404011 mwPlyGetCnvBottomUp: ..." names this API.
u32 mwPlyGetCnvBottomUp(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E404011 mwPlyGetCnvBottomUp: handle is invalid.");
        return 0;
    }
    return self->field_0x74;
}

void MWSFD_GetZfrmRange(MWSFDPLY* self, MwlSfdFrmInf* frm, s32* zmin, s32* zmax) {
    SFXHandle* sfx = self->sfx;
    SFXStmInf inf;

    MWSFD_CnvFrmInfToSfx(self, frm, &inf);
    SFX_GetZfrmRange(sfx, &inf, zmin, zmax);
}

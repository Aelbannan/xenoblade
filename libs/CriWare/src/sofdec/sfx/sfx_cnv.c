// sfx_cnv.c - conversion of a decoded frame through the pixel converters (CFT)

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfx/sfx_types.h"

void sfxcnv_ExecCnvFrmByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst, BOOL useTbl);
void sfxcnv_ExecCopyAlphaByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst);
void sfxcnv_MakeCftSrcBuf(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* src);

/* Whether the converted picture has half the lines of the frame: these modes
 * put the alpha picture into the lower half of the frame */
static s32 sfxcnv_IsCnvUpHalf(s32 compoMode) {
    s32 ret;

    switch (compoMode) {
    case 0x11:
    case 0x31:
    case 0x41:
    case 0x51:
    case 0x61:
    case 0x71:
    case 0xF1:
    case 0x111:
    case 0x1001:
        ret = 0;
        break;
    case 0x21:
    case 0x101:
        ret = 1;
        break;
    default:
        SFXLIB_Error(NULL, NULL, "E201312: sfxcnv_IsCnvUpHalf : compo is invalid.");
        ret = 0;
        break;
    }
    return ret;
}

BOOL SFX_IsMergeField(SFXHandle* self, SFXStmInf* inf) {
    BOOL ret;
    s32 splitField;

    if (SFX_GetForceSplitField() == 1) {
        return FALSE;
    }
    splitField = SFX_GetSplitField(self);
    switch (splitField) {
    case -1:
        ret = FALSE;
        if (inf->sudDat != NULL && SUD_AnalyTypeDivField(inf->sudDat, inf->sudLen) == 1 &&
            SFX_GetProgOut(self) == 0) {
            ret = TRUE;
        }
        break;
    case 0:
        ret = FALSE;
        break;
    case 1:
        ret = TRUE;
        break;
    default:
        ret = FALSE;
        break;
    }
    return ret;
}

void sfxcnv_MakeTable(SFXHandle* self, SFXStmInf* inf, s32 tblType) {
    BOOL needUpdate = TRUE;
    s32 curType = self->tblType;

    /* Rebuild the composition table unless the mode is unchanged and the
     * table type needs no refresh (4/5 -> static, 2 -> alpha-dependent). */
    if (curType == 0x64) {
        needUpdate = FALSE;
    } else if (curType == tblType) {
        switch (tblType) {
        case 2:
            if (SFXA_IsNeedUpdateLumiTbl(self->alpha) != 1) {
                needUpdate = FALSE;
            }
            break;
        case 4:
        case 5:
        case 1:
        case 0x15:
            needUpdate = FALSE;
            break;
        default:
            break;
        }
    }

    if (needUpdate != TRUE) {
        return;
    }

    self->tblType = tblType;

    /* Retail dispatches with a compare chain (no address jumptable). */
    switch (tblType) {
    case 0x0B:
    case 0x0D:
        SFXZ_MakeCnvZTbl(self->zmv, inf->frmNo, self->tbl[0]);
        break;
    case 0x02:
        SFXA_MakeAlpLumiTbl(self->alpha, inf->frmNo, self->tbl[0]);
        break;
    case 0x04:
        SFXA_MakeAlp3110Tbl(self->alpha, inf->frmNo, self->tbl[0]);
        break;
    case 0x05:
        SFXA_MakeAlp3211Tbl(self->alpha, inf->frmNo, self->tbl[0]);
        break;
    case 0x15: {
        void (*fn)(u8* tbl) = self->makeColAdjTable;
        u8* tbl = self->tbl[0];

        if (fn != NULL) {
            fn(tbl);
        }
        break;
    }
    case 0x01:
        SFXCNV_MakeCcirFromY(self->tbl[0]);
        break;
    default:
        SFXLIB_Error(self, inf, "E201311: sfxcnv_MakeTable : compo is not support.");
        break;
    }
}

// dead-stripped: retail pool string "E202282: SFX_MakeTblZ16 : zclip is not set." (pool +0x62)
void SFX_MakeTblZ16(void) {
    SFXLIB_Error(NULL, NULL, "E202282: SFX_MakeTblZ16 : zclip is not set.");
}

// dead-stripped: retail pool string "E202281: SFX_MakeTblZ32 : zclip is not set." (pool +0x8E)
void SFX_MakeTblZ32(void) {
    SFXLIB_Error(NULL, NULL, "E202281: SFX_MakeTblZ32 : zclip is not set.");
}

/* Level of each luma value 16-235 stretched to 0-255 */
void SFXCNV_MakeCcirFromY(u8* tbl) {
    s32 i;
    for (i = 0; i < 16; i++) {
        tbl[i] = 0;
    }
    for (i = 16; i < 0xEC; i++) {
        tbl[i] = (u8)(s32)(1.164f * (i - 16) + 0.5f);
    }
    for (i = 0xEC; i < 0x100; i++) {
        tbl[i] = 0xFF;
    }
}

void SFX_SetCnvFrmCbFunc(SFXHandle* self, void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para)) {
    self->cnvFrm = fn;
}

void SFX_SetCopyAlphaCbFunc(SFXHandle* self, void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para)) {
    self->copyAlpha = fn;
}

void SFX_SetMakeLumiTableCbFunc(SFXHandle* self, void (*fn)(s32 arg0, s32 arg1, s32 arg2, u8* tbl)) {
    self->alpha->makeLumiTable = fn;
}

void SFX_SetMakeAlp3TableCbFunc(SFXHandle* self, void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2)) {
    self->alpha->makeAlp3211Table = fn;
}

void SFX_SetMakeAlp3110TableCbFunc(SFXHandle* self, void (*fn)(u8* tbl, s32 alp0, s32 alp1, s32 alp2)) {
    self->alpha->makeAlp3110Table = fn;
}

void SFX_SetMakeColAdjTableCbFunc(SFXHandle* self, void (*fn)(u8* tbl)) {
    self->makeColAdjTable = fn;
}

void SFX_CnvFrmByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst) {
    s32 compoMode;

    compoMode = self->compoMode;
    if (compoMode == 0) {
        compoMode = SFXINF_GetStmInf(inf, "COMPO");
        self->compoMode = compoMode;
    }

    switch (compoMode) {
    case 0x11:
        if (inf->colAdj == 1) {
            goto cnvByLumiTable;
        }
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, FALSE);
        break;
    case 0x1001:
    cnvByLumiTable:
        sfxcnv_MakeTable(self, inf, 0x15);
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, TRUE);
        break;
    case 0x21:
        sfxcnv_MakeTable(self, inf, 1);
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, FALSE);
        sfxcnv_ExecCopyAlphaByCbFunc(self, inf, dst);
        break;
    case 0x31:
        sfxcnv_MakeTable(self, inf, 2);
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, TRUE);
        break;
    case 0x41:
    case 0x51:
    case 0x61: {
        s32 tblType;
        if (compoMode == 0x51) {
            tblType = 4;
        } else if (compoMode == 0x61) {
            tblType = 5;
        } else {
            tblType = 5;
            if (inf->fxType == 0x51) {
                tblType = 4;
            }
        }
        sfxcnv_MakeTable(self, inf, tblType);
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, TRUE);
        break;
    }
    case 0x101:
        sfxcnv_ExecCnvFrmByCbFunc(self, inf, dst, FALSE);
        break;
    default:
        SFXLIB_Error(self, inf, "E4111902: sfxcnv_ChkCompoByCbFunc : compo is not support.");
        break;
    }
}

void sfxcnv_ExecCnvFrmByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst, BOOL useTbl) {
    SFXCftBuf src;
    SFXCnvPara para;
    void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para);

    memset(&src, 0, sizeof(src));
    sfxcnv_MakeCftSrcBuf(self, inf, &src);
    if (useTbl == TRUE) {
        para.tbl = self->tbl[0];
    } else {
        para.tbl = NULL;
    }
    para.work = self->work;
    if (self->outHeight == 0) {
        para.outHeight = inf->height;
        SFXLIB_Error(self, inf, "E05070806: please set pitch by mwPlyFxSetOutBufPitchHeight().");
    } else {
        para.outHeight = self->outHeight;
    }
    if (SFX_IsMergeField(self, inf) == TRUE) {
        para.mergeField = 1;
    } else {
        para.mergeField = 0;
    }
    if (SFX_GetCnvBottomUp(self) == 1) {
        /* start at the last line and go up */
        dst->plane[0].ptr += dst->plane[0].pitch * (dst->plane[0].height - 1);
        dst->plane[0].pitch = -dst->plane[0].pitch;
    }
    fn = self->cnvFrm;
    if (fn != NULL) {
        fn(&src, dst, &para);
    }
}

void sfxcnv_MakeCftSrcBuf(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* src) {
    memset(src, 0, sizeof(*src));
    switch (inf->bufFmt) {
    case 1:
        src->numPlane = 1;
        src->plane[0].ptr = inf->y.ptr;
        src->plane[0].width = inf->width;
        src->plane[0].height = inf->y.height;
        src->plane[0].pitch = inf->y.pitch;
        break;
    case 2:
        src->numPlane = 1;
        src->plane[0].ptr = inf->y.ptr;
        src->plane[0].width = inf->width;
        src->plane[0].height = inf->y.height;
        src->plane[0].pitch = inf->y.pitch;
        break;
    case 3:
        src->numPlane = 3;
        src->plane[0].ptr = inf->y.ptr;
        src->plane[0].width = inf->width;
        src->plane[0].height = inf->y.height;
        src->plane[0].pitch = inf->y.pitch;
        src->plane[1].ptr = inf->cb.ptr;
        src->plane[1].width = inf->width / 2;
        src->plane[1].height = inf->cb.height;
        src->plane[1].pitch = inf->cb.pitch;
        src->plane[2].ptr = inf->cr.ptr;
        src->plane[2].width = inf->width / 2;
        src->plane[2].height = inf->cr.height;
        src->plane[2].pitch = inf->cr.pitch;
        break;
    default:
        SFXLIB_Error(self, inf, "E4111901: sfxcnv_MakeCftSrcBuf : frame format is invalid.");
        break;
    }
}

/* The alpha picture is in the lower half of the frame */
void sfxcnv_ExecCopyAlphaByCbFunc(SFXHandle* self, SFXStmInf* inf, SFXCftBuf* dst) {
    SFXCftBuf src;
    SFXCftBuf alp;
    SFXCnvPara para;
    void (*fn)(SFXCftBuf* src, SFXCftBuf* dst, SFXCnvPara* para);
    s32 ofs;

    sfxcnv_MakeCftSrcBuf(self, inf, &src);
    switch (inf->bufFmt) {
    case 1:
    case 2:
        break;
    case 3:
        ofs = src.plane[0].pitch * src.plane[0].height / 2;
        src.plane[0].ptr += ofs;
        src.plane[1].ptr += ofs / 2;
        src.plane[2].ptr += ofs / 2;
        alp.plane[0].ptr = dst->plane[0].ptr;
        alp.plane[0].width = dst->plane[0].width;
        alp.plane[0].height = dst->plane[0].height;
        if (self->outPitch == 0) {
            alp.plane[0].pitch = src.plane[0].width * 4;
            SFXLIB_Error(self, inf, "E05070807: please set pitch by mwPlyFxSetOutBufPitchHeight().");
        } else if (self->unitWidth == 0 && self->bytePerPixelOut != 0) {
            alp.plane[0].pitch = self->outPitch / self->bytePerPixelOut;
        } else {
            alp.plane[0].pitch = self->outPitch;
        }
        break;
    default:
        SFXLIB_Error(self, inf, "E4011801: sfxcnv_ExecCopyAlphaByCbFunc : frame format is invalid.");
        break;
    }
    if (SFX_SetCcirFx() == 1) {
        para.tbl = self->tbl[0];
    } else {
        para.tbl = NULL;
    }
    fn = self->copyAlpha;
    if (fn != NULL) {
        fn(&src, &alp, &para);
    }
}

void SFX_SetBytePerPixelOutBuf(SFXHandle* self, s32 num) {
    self->bytePerPixelOut = num;
}

void sfxcnv_MakeDstBufInf(SFXHandle* self, SFXStmInf* inf, u8* buf, SFXCftBuf* dst, s32 idx) {
    s32 pitch;

    dst->plane[idx].ptr = buf;
    dst->plane[idx].width = inf->width;
    if (sfxcnv_IsCnvUpHalf(self->compoMode) == 1) {
        dst->plane[idx].height = inf->height / 2;
    } else {
        dst->plane[idx].height = inf->height;
    }
    pitch = self->outPitch;
    if (pitch == 0) {
        pitch = inf->width;
        SFXLIB_Error(self, inf, "E05070809: please set pitch by mwPlyFxSetOutBufPitchHeight().");
    } else if (self->unitWidth == 0 && self->bytePerPixelOut != 0) {
        pitch = pitch / self->bytePerPixelOut;
    }
    dst->plane[idx].pitch = pitch;
}

void SFX_Make2PlaneCftDstBuf(SFXHandle* self, SFXStmInf* inf, u8* buf0, u8* buf1, SFXCftBuf* dst,
                             s32 xOfs, s32 yOfs, s32 width, s32 height) {
    inf->width = width;
    inf->height = height;
    SFX_ShiftYccPtrByPix(inf, xOfs, yOfs);
    memset(dst, 0, sizeof(*dst));
    sfxcnv_MakeDstBufInf(self, inf, buf0, dst, 0);
    sfxcnv_MakeDstBufInf(self, inf, buf1, dst, 1);
    dst->numPlane = 2;
}

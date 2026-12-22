// mwsfdcre.c - creation and destruction of a movie player

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/adx/sj/sj.h"

#define ALIGN16(n) (((n) + 15) / 16 * 16)
#define ALIGN32(n) (((n) + 31) / 32 * 32)

/* work of the SFX layer when additional information is read from the stream */
#define MWSFCRE_AINF_SIZ 0x20000

extern SfdTrcRec sTraceCreateSofdec;
extern SfdTrcRec sTraceDestroy;

/* .bss globals (retail 0x805FF2E0..0x805FF398, 0xB8 bytes). */
s32 sSfdWorkArea = 0;       /* +0x00 */
u8* sSfdStmBufPos = 0;      /* +0x04 */
s32 sSfdStmBufEnd = 0;      /* +0x08 */
/* Work-buffer sizes from mwsfcre_CalcWorkStmBuf and the outer frame pool. */
s32 sSfdStmBufSize = 0;     /* +0x0c */
s32 sSfdWorkOutC = 0;       /* +0x10 */
s32 sSfdWorkOutD = 0;       /* +0x14 */
s32 sSfdWorkOutE = 0;       /* +0x18 */
s32 sSfdWorkOutF = 0;       /* +0x1c */
s32 sSfdFrmPoolSize0 = 0;   /* +0x20 */
s32 sSfdFrmPoolSize1 = 0;   /* +0x24 */
/* +0x28..+0xb8: no retained code refers to the rest, so its variables are unknown. */
extern s32 sSfdBufAlign;
extern SfdMpvPara sMpvInfo;
extern SfdAdxtPara sAdxtConfig;
extern SfdCreateCfg sSfdCondTblMode1;
extern SfdCreateCfg sSfdCondTblMode2;
extern SfdCreateCfg sSfdCondTblMode3;

extern void MWSFSVM_Error(const char* message, ...);
extern u32 MWSFLIB_SetErrCode(u32 code);
extern MWSFDLibWork* MWSFLIB_GetLibWorkPtr(void);
extern s32 MWSFD_GetUsePicUsr(void);
extern void MWSFD_SetProhibitServer(s32 val);
extern void MWSFLIB_SfdErrFunc(u32 hndl, u32 err);

extern s32 SFD_Stop(SfdHandle* sfd);
extern s32 SFD_Destroy(SfdHandle* sfd);
extern s32 SFD_SetSupplySj(SfdHandle* sfd, SfdSupplySj* sup);
extern void SFD_SetPicUsrBuf(SfdHandle* sfd, void* buf, s32 height, s32 siz1);
extern void SFD_SetCond(SfdHandle* sfd, u32 cond, u32 val);
extern void SFD_SetMpvCond(SfdHandle* sfd, u32 cond, u32 val);
extern void SFD_SetMpvParaTbl(SfdMpvPara* para, u8** rfb, u8** ta);
extern void SFD_SetAdxtPara(SfdAdxtPara* para);
extern SfdHandle* SFD_Create(SfdCreateCfg* cfg, void* extra);
extern s32 SFD_GetSofdecHeader(SfdHandle* sfd, s32 arg, u32* out);
/* SFD_SetErrFn() in the error texts */
extern s32 criware_803C0D94(SfdHandle* sfd, void (*errFn)(u32, u32), u32 errArg);

extern void fn_803A537C(MWSFDPLY* self);
extern s32 mwSfdStopDec(MWSFDPLY* self);

extern s32 MWSFSFX_CalcHnWorkSiz(s32 width, s32 height);
extern struct SFXHandle* MWSFSFX_Create(void* work, u32 size, s32 width, s32 height);
extern void MWSFSFX_Destroy(struct SFXHandle* sfx);
extern void MWSFSFX_SetCompoMode(MWSFDPLY* self, s32 mode);
extern s32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm* prm);
extern SJ MWSFTAG_CreateAinfSj(MWSFDPLY* self);
extern void MWSFTAG_DestroyAinfSj(MWSFDPLY* self);
extern s32 MWSFTAG_SetAinfSj(MWSFDPLY* self);
extern void MWSFTAG_InitTagInf(MWSFDPLY* self);
extern void LSC_Destroy(void* lsc);
extern void* LSC_Create(SJ sj);
extern void LSC_SetStmHndl(void* lsc, void* stm);
extern void MWSTM_Destroy(void* stm);
extern void* MWSTM_Create(SJ sj);
extern void MWSST_Destroy(MwsfSstHn* sst);
extern SJ SJRBF_Create(u8* buf, s32 siz, s32 ext);
extern SJ SJUNI_Create(s32 mode, u8* work, s32 siz);
extern void MWSFPLY_SetFlowLimit(MWSFDPLY* self);
extern void MWSFFRM_InitSfhInfTable(MWSFDPLY* self);
extern void MWSFFRM_SetShfCbFn(MWSFDPLY* self);
extern void MWSFSVR_SetHnMwplySvrFlg(MWSFDPLY* self, s32 flg);
extern void MWSFSVR_SetHnSfdSvrFlg(MWSFDPLY* self, s32 flg);

extern int sprintf(char* buf, const char* fmt, ...);
extern void* memset(void* dst, int val, size_t n);

s32 mwsfcre_IsOuterFrmPoolUsed(MwsfdCrePrm* prm);
MWSFDPLY* mwPlyCreateSofdec(MwsfdCrePrm* prm);
s32 mwsfcre_MallocCompoWork(MWSFDPLY* self);
void criware_803A09B4(MWSFDPLY* self);
void mwply_Destroy(MWSFDPLY* self);

/* One 4:2:0 picture: luma lines and chroma lines are padded to 32 bytes */
static s32 mwsfcre_CalcFrmSiz(s32 width, s32 height) {
    s32 h;
    s32 w;

    w = ALIGN16(width);
    h = ALIGN16(height);
    return h * ALIGN32(w) + h / 2 * ALIGN32(w / 2) * 2 + 32;
}

/* The same for a buffer format of the creation parameters */
static s32 mwsfcre_CalcFrmSizByFmt(s32 width, s32 height, s32 buffmt) {
    if ((u32)buffmt > 3) {
        MWSFSVM_Error("E206011 MwsfdCrePrm: illigal buffmt.");
    }
    return mwsfcre_CalcFrmSiz(width, height);
}

/* Sizes of the reference frames and of the display frames, nothing when the
 * caller supplies them */
static void mwsfcre_CalcWorkFrmBuf(MwsfdCrePrm* prm, s32* rfbSiz, s32* tabSiz) {
    if (mwsfcre_IsOuterFrmPoolUsed(prm) == 1) {
        *rfbSiz = 0;
        *tabSiz = 0;
    } else {
        s32 numFrm = prm->numFrm;
        s32 width = prm->width;
        s32 height = prm->height;
        s32 siz;

        siz = mwsfcre_CalcFrmSizByFmt(width, height, prm->buffmt);
        *rfbSiz = siz * 2;
        *tabSiz = numFrm * siz;
    }
}

/* Whether streams of the format can hold ADX sound */
static s32 mwsfcre_IsUseAdxt(s32 fmt) {
    if ((u32)(fmt - 6) <= 2 || (u32)(fmt - 2) <= 1 || fmt == 10) {
        return 0;
    }
    return 1;
}

void mwsfcre_CalcWorkStmBuf(MwsfdCrePrm* prm, s32* stmSiz, s32* vidSiz, s32* audSiz, s32* field3,
                            s32* adxtSiz, s32* adxtWorkSiz) {
    s32 fmt = prm->fmt;
    s32 maxBps = prm->maxBps;
    s32 maxStm = prm->maxStm;

    if (maxStm <= 0) {
        maxStm = 1;
    }
    if (prm->field_0x38 != 0) {
        if (maxBps != 0) {
            f32 sec = prm->field_0x3c;
            s32 lim = (s32)(sec * (f32)maxBps);

            maxBps = 0x8000;
            if (lim > 0x8000) {
                maxBps = lim;
            }
        }
        maxStm = 1;
    }

    if (fmt == 2 || fmt == 6 || fmt == 8 || fmt == 10) {
        *stmSiz = (maxStm * ((maxBps / 8 / 2048) << 11));
        *vidSiz = 0;
        *audSiz = 0;
        *field3 = 0;
        *adxtSiz = 0;
        *adxtWorkSiz = 0;
    } else if (fmt == 3 || fmt == 7) {
        s32 d = maxBps / 8 / 2048;
        s32 base = d << 11;
        *stmSiz = (maxStm * base);
        *vidSiz = 0;
        *audSiz = (base / 2) + 0x800;
        *field3 = 0;
        *adxtSiz = 0;
        *adxtWorkSiz = 0;
    } else {
        s32 d = maxBps / 8 / 2048;
        s32 base = d << 11;
        *stmSiz = (maxStm * base);
        *vidSiz = 0;
        *audSiz = (base / 2) + 0x800;
        *field3 = 0x5DCC;
        *adxtSiz = 0x5F0C;
        *adxtWorkSiz = 0xC1C0;
    }
}

/* Work size a player needs for the parameters */
s32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm* prm) {
    s32 adxtWorkSiz;
    s32 adxtSiz;
    s32 siz3;
    s32 audSiz;
    s32 vidSiz;
    s32 stmSiz;
    s32 rfbSiz;
    s32 tabSiz;
    s32 siz;
    s32 sfxSiz;

    if (prm == NULL) {
        MWSFSVM_Error("E1122613 mwPlyCalcWorkCprmSfd: cprm is NULL.");
        return 0;
    }
    if (prm->fmt == 7 || prm->fmt == 6 || prm->fmt == 10) {
        MWSFSVM_Error("E7092501 mwPlyCalcWorkCprmSfd: M4V is not support.");
        return 0;
    }
    if ((prm->fmt == 9 || prm->fmt == 8 || prm->fmt == 11) && fn_803A7328() == 0) {
        MWSFSVM_Error("E7092502 mwPlyCalcWorkCprmSfd: H264 is not support.");
        return 0;
    }
    mwsfcre_CalcWorkStmBuf(prm, &stmSiz, &vidSiz, &audSiz, &siz3, &adxtSiz, &adxtWorkSiz);
    mwsfcre_CalcWorkFrmBuf(prm, &rfbSiz, &tabSiz);
    siz = adxtWorkSiz + ((vidSiz + audSiz + siz3) + (stmSiz + rfbSiz + tabSiz + adxtSiz)) + 0x5060;
    sfxSiz = MWSFSFX_CalcHnWorkSiz(prm->width, prm->height);
    if (MWSFTAG_IsUseAinfSj(prm) == 1) {
        sfxSiz += MWSFCRE_AINF_SIZ;
    }
    return siz + sfxSiz;
}

s32 mwsfcre_IsOuterFrmPoolUsed(MwsfdCrePrm* prm) {
    s32 ret = 1;
    u8** ptr;
    s32 num;
    s32 siz;
    s32 width;
    s32 height;
    s32 i;

    num = prm->outerFrmPoolNum;
    siz = prm->outerFrmPoolSiz;
    ptr = prm->outerFrmPoolPtr;
    width = prm->width;
    height = prm->height;
    if (num > 0 || siz > 0 || ptr != NULL) {
        if (siz < mwsfcre_CalcFrmSiz(width, height)) {
            MWSFSVM_Error("E6081102 outer_frmpool_size error");
            ret = 0;
        }
        if (ptr == NULL) {
            MWSFSVM_Error("E9102201 outer_frmpool_ptr error");
            ret = 0;
        }
        for (i = 0; i < num; i++) {
            if (ptr[i] == NULL) {
                MWSFSVM_Error("E6081103 outer_frmpool_ptr error");
                ret = 0;
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}

void MWSFCRE_SetSupplySj(MWSFDPLY* self) {
    SJ sj = self->sj;
    SfdHandle* sfd = self->sfd;
    SfdSupplySj sup;

    if (sj == NULL) {
        return;
    }
    if (sj == self->uni) {
        sup.type = SFD_SJ_UNI;
        sup.sj = sj;
        sup.base = NULL;
        sup.size = 0;
        sup.extra = 0;
        sup.field_0x14 = 0;
    } else if (sj == self->rbf) {
        sup.type = SFD_SJ_RBF;
        sup.sj = sj;
        sup.base = self->rbfBuf;
        sup.size = self->rbfSiz;
        sup.extra = self->rbfExt;
        sup.field_0x14 = 0;
    } else {
        sup.type = self->usrSjType;
        sup.sj = sj;
        sup.base = self->usrSjBuf;
        sup.size = self->usrSjSiz;
        sup.extra = self->usrSjExt;
        sup.field_0x14 = 0;
    }
    if (self->sj == self->uni) {
        SFD_SetCond(self->sfd, 0x55, 1);
        SFD_SetCond(self->sfd, 0x56, 0x800);
    } else {
        SFD_SetCond(self->sfd, 0x55, 0);
        SFD_SetCond(self->sfd, 0x56, 4);
    }
    if (SFD_SetSupplySj(sfd, &sup) != 0) {
        MWSFLIB_SetErrCode(-0x138);
        MWSFSVM_Error("E20010703B MWSFCRE_SetSupplySj");
    }
}

/* The two reference frames */
s32 mwsfcre_MallocRfb(MWSFDPLY* self, MwsfdCrePrm* prm, u8** rfb) {
    s32 num = prm->outerFrmPoolNum;
    s32 siz = mwsfcre_CalcFrmSiz(prm->width, prm->height);
    s32 ret = 0;

    if (num != 0) {
        if (num < 2) {
            goto fail;
        }
        if (prm->outerFrmPoolSiz < siz) {
            goto fail;
        }
        if (prm->outerFrmPoolSiz >= siz) {
            goto good;
        }
    fail:
        rfb[0] = NULL;
        ret = -1;
        rfb[1] = NULL;
        goto check;
    good:
        rfb[0] = prm->outerFrmPoolPtr[0];
        rfb[1] = prm->outerFrmPoolPtr[1];
    } else {
        rfb[0] = criware_803A3AE4(self, siz);
        rfb[1] = criware_803A3AE4(self, siz);
    }
check:
    if (rfb[0] == NULL || rfb[1] == NULL) {
        ret = -1;
    }
    return ret;
}

/* The display frames */
s32 mwsfcre_MallocTab(MWSFDPLY* self, MwsfdCrePrm* prm, u8** tab) {
    s32 numFrm = prm->numFrm;
    s32 ret = 0;
    s32 i;
    s32 siz;
    s32 width = prm->width;
    s32 height = prm->height;

    siz = mwsfcre_CalcFrmSizByFmt(width, height, prm->buffmt);
    if (prm->outerFrmPoolNum != 0) {
        if (prm->outerFrmPoolNum < numFrm + 2 || prm->outerFrmPoolSiz < siz) {
            ret = -1;
        } else {
            for (i = 0; i < numFrm; i++) {
                tab[i] = prm->outerFrmPoolPtr[i + 2];
                if (tab[i] == NULL) {
                    ret = -1;
                }
            }
        }
    } else {
        for (i = 0; i < numFrm; i++) {
            tab[i] = criware_803A3AE4(self, siz);
            if (tab[i] == NULL) {
                ret = -1;
            }
        }
    }
    return ret;
}

/* Creation parameters for the format and the ring buffer of the reader */
void criware_eu_803A29E0(s32 fmt, s32 arg1, SfdCreateCfg* cfg, MWSFDPLY* self) {
    switch (fmt) {
    case 1:
        *cfg = sSfdCondTblMode1;
        self->rbfBuf = sSfdStmBufPos;
        self->rbfSiz = sSfdStmBufEnd - sSfdBufAlign;
        self->rbfExt = sSfdBufAlign;
        break;
    case 2:
        *cfg = sSfdCondTblMode2;
        self->rbfBuf = sSfdStmBufPos;
        self->rbfSiz = sSfdStmBufEnd - 0x800;
        self->rbfExt = 0x800;
        break;
    case 3:
        *cfg = sSfdCondTblMode3;
        self->rbfBuf = sSfdStmBufPos;
        self->rbfSiz = sSfdStmBufEnd - sSfdBufAlign;
        self->rbfExt = sSfdBufAlign;
        break;
    case 8:
        MWSFSVM_Error("E09101602 ENV_ASVD_H264 is not support.");
        break;
    case 9:
        MWSFSVM_Error("E09101601 ENV_ASVD_H264 is not support.");
        break;
    case 11:
        MWSFSVM_Error("E09101601 ENV_H264_TS is not support.");
        break;
    }
}

/* The parameters of the MPV decoder */
static void mwsfcre_SetMpvPara(MwsfdCrePrm* prm, s32 numFrm) {
    sMpvInfo.height = prm->height;
    sMpvInfo.width = prm->width;
    sMpvInfo.rfbAdr = 0;
    sMpvInfo.field_0x00 = ALIGN32(prm->width / 2);
    sMpvInfo.field_0x04 = prm->height / 2;
    sMpvInfo.field_0x14 = prm->width;
    sMpvInfo.field_0x18 = prm->height;
    sMpvInfo.numFrm = numFrm;
    sMpvInfo.frmAdr = 0;
}

/* Mode of the decoder for a buffer format of the creation parameters */
static s32 mwsfcre_CnvBufFmt(s32 buffmt) {
    s32 ret;

    switch (buffmt) {
    case 0:
        ret = 3;
        break;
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
        MWSFSVM_Error("E206011 MwsfdCrePrm: illigal buffmt.");
        ret = 3;
        break;
    }
    return ret;
}

/* Allocates the memory of the decoder and creates it */
SfdHandle* mwsfcre_CreateSfd(MWSFDPLY* self, MwsfdCrePrm* prm) {
    SfdCreateCfg cfg;
    u8* tab[16];
    u8* rfb[2];
    s32 numFrm = prm->numFrm;
    s32 width = prm->width;
    s32 height = prm->height;
    s32 modeIdx;
    s32 rfbErr;
    s32 tabErr;
    u8* bufs;
    u8* stm;
    u8* adxtBuf;
    u8* adxtWork;
    u8* picUsr;
    u8* work;
    s32* skg;
    u8* work4e0;
    u8* work100;
    SfdHandle* sfd;

    mwsfcre_CalcWorkStmBuf(prm, &sSfdStmBufEnd, &sSfdStmBufSize, &sSfdWorkOutC, &sSfdWorkOutD,
                           &sSfdWorkOutE, &sSfdWorkOutF);
    mwsfcre_CalcWorkFrmBuf(prm, &sSfdFrmPoolSize0, &sSfdFrmPoolSize1);
    bufs = criware_803A3AE4(self, sSfdStmBufSize + sSfdWorkOutC + sSfdWorkOutD + 0x20);
    stm = criware_803A3AE4(self, sSfdStmBufEnd + 0x40);
    rfbErr = mwsfcre_MallocRfb(self, prm, rfb);
    tabErr = mwsfcre_MallocTab(self, prm, tab);
    if (mwsfcre_IsUseAdxt(prm->fmt) == 1) {
        adxtBuf = criware_803A3AE4(self, sSfdWorkOutE);
        adxtWork = criware_803A3AE4(self, sSfdWorkOutF);
    } else {
        adxtBuf = NULL;
        adxtWork = NULL;
    }
    picUsr = criware_803A3AE4(self, 0x800);
    work = criware_803A3AE4(self, 0x4000);
    skg = (s32*)criware_803A3AE4(self, 0x100);
    work4e0 = criware_803A3AE4(self, 0x4e0);
    work100 = criware_803A3AE4(self, 0x100);
    self->uniWorkSiz = 0x120;
    self->uniWork = criware_803A3AE4(self, 0x120);
    if (bufs == NULL || stm == NULL || rfbErr != 0 || tabErr != 0 || work == NULL || skg == NULL ||
        picUsr == NULL || work100 == NULL || self->uniWork == NULL || work4e0 == NULL) {
        MWSFSVM_Error("E2053002 not enough work");
        criware_803A3A48(self);
        return NULL;
    }
    if (mwsfcre_IsUseAdxt(prm->fmt) == 1 && (adxtBuf == NULL || adxtWork == NULL)) {
        MWSFSVM_Error("E4041301 not enough work");
        criware_803A3A48(self);
        return NULL;
    }

    sSfdStmBufPos = (u8*)(((u32)stm + 0x3f) & ~0x3f);
    mwsfcre_SetMpvPara(prm, numFrm);
    sAdxtConfig.buf = adxtBuf;
    sAdxtConfig.work = adxtWork;
    criware_eu_803A29E0(prm->fmt, prm->field_0x40, &cfg, self);
    cfg.packSiz = sSfdBufAlign;
    if (sSfdStmBufSize != 0) {
        sSfdStmBufSize = sSfdStmBufSize - sSfdStmBufSize % sSfdBufAlign;
    }
    modeIdx = mwsfcre_CnvBufFmt(prm->buffmt);
    cfg.stmBuf = bufs;
    cfg.bufSiz[0] = sSfdStmBufSize;
    cfg.bufSiz[1] = sSfdWorkOutC;
    cfg.bufSiz[2] = sSfdWorkOutD;
    cfg.field_0x28 = sSfdStmBufEnd;
    cfg.field_0x30 = numFrm;
    cfg.field_0x34 = prm->field_0x34;
    cfg.width = width;
    cfg.height = height;
    cfg.modeIdx = modeIdx;
    cfg.work = work;
    cfg.workSize = 0x4000;
    cfg.field_0x4c = 0;
    SFD_SetMpvParaTbl(&sMpvInfo, rfb, tab);
    if (prm->fmt == 1 || prm->fmt == 9) {
        SFD_SetAdxtPara(&sAdxtConfig);
    }

    sfd = SFD_Create(&cfg, NULL);
    if (sfd == NULL) {
        MWSFLIB_SetErrCode(-0x131);
        MWSFSVM_Error("E20010703C mwPlyCreateSofdec: create error");
        return NULL;
    }
    if (criware_803C0D94(sfd, MWSFLIB_SfdErrFunc, (u32)self) != 0) {
        MWSFLIB_SetErrCode(-0x12f);
        MWSFSVM_Error("E20010703D mwPlyCreateSofdec: set errcb");
        return NULL;
    }
    skg[0] = 1;
    self->skg = skg;
    if (skg == NULL) {
        MWSFSVM_Error("E410142 mwPlyCreateSofdec: can't skghn.");
        return NULL;
    }
    self->field_0x4e8 = work100;
    self->field_0x4ec = 0x100;
    self->picUsr.buf = picUsr;
    self->picUsr.size = 0x800;
    self->picUsr.count = 0x40;
    self->picUsrTgt = &self->picUsr;
    self->field_0x638 = 0;
    self->field_0x678 = 0;
    self->field_0x67c = 0;
    self->field_0x680 = 0;
    return sfd;
}

#pragma push
#pragma auto_inline off  // noinline-ok: retail keeps these helpers out of line; -inline noauto loses MWSFCRE_ResetSfdHn
void mwsfcre_AttachPicUsrBuf(MWSFDPLY* self) {
    MwsfPicUsrBuf* tgt = self->picUsrTgt;
    if (tgt == NULL) {
        MWSFSVM_Error("E02120501 Internal Error: mwsfcre_AttachPicUsrBuf().");
    } else {
        void* buf;
        s32 count;
        s32 size;
        s32 h = self->prm.numFrm;
        count = tgt->count;
        size = tgt->size;
        buf = tgt->buf;
        if (size < (h + 3) * count) {
            MWSFSVM_Error("E02120502 mwsfcre_AttachPicUsrBuf(): usrdatbuf is short.");
        } else if (MWSFD_GetUsePicUsr() == 1) {
            SFD_SetPicUsrBuf(self->sfd, buf, h + 3, count);
        }
    }
}
#pragma pop

// name-guess: retail string E02120503 names mwPlyAttachPicUsrBuf().
void mwPlyAttachPicUsrBuf(MWSFDPLY* self) {
    MwsfPicUsrBuf* tgt = self->picUsrTgt;
    if (tgt == NULL || tgt->size < (self->prm.numFrm + 3) * tgt->count) {
        MWSFSVM_Error("E02120503 mwPlyAttachPicUsrBuf(): bufsize is short.");
        return;
    }
    SFD_SetPicUsrBuf(self->sfd, tgt->buf, self->prm.numFrm + 3, tgt->count);
}

// name-guess: retail string E20010703E names MWSFCRE_DestroySfd.
void MWSFCRE_DestroySfd(MWSFDPLY* self) {
    if (self->sfd != NULL && SFD_Destroy(self->sfd)) {
        MWSFLIB_SetErrCode(-0x132);
        MWSFSVM_Error("E20010703E MWSFCRE_DestroySfd");
    }
}


void MWSFCRE_SetCondSfd(MWSFDPLY* ply, MwsfdCrePrm* prm, u32 a, u32 b) {
    SfdHandle* sfd = ply->sfd;
    SFD_SetCond(sfd, 8, 0);
    SFD_SetCond(sfd, 1, 1);
    SFD_SetCond(sfd, 0, 0);

    /* Single-precision compare: if the float addition rounded up past the
     * true integer value, walk the truncation back down by 1. The expression
     * is intentionally re-written at each use (no temp var): MWCC must not
     * CSE the four conversions. */
    s32 ms = a * b * 1000;
    s32 n;
    if ((f32)(s32)(0.5f + ms) > 0.5f + ms) {
        n = (s32)(0.5f + ms) - 1;
    } else {
        n = (s32)(0.5f + ms);
    }

    SFD_SetCond(sfd, 0x2d, n);
    SFD_SetCond(sfd, 0x2c, n);
    SFD_SetCond(sfd, 0x2a, n);
    SFD_SetCond(sfd, 0xf, 2);
    SFD_SetCond(sfd, 0x33, 0);
    SFD_SetCond(sfd, 0xe, 0);
    SFD_SetCond(sfd, 0x1c, 0);
    SFD_SetMpvCond(sfd, 5, 0);
}


s32 MWSFCRE_ResetSfdHn(MWSFDPLY* self) {
    SfdHandle* sfd = self->sfd;
    self->sfd = NULL;
    if (SFD_Stop(sfd)) {
        MWSFSVM_Error("E0203261 MWSFCRE_ResetSfdHn: SFD_Stop() failed.");
        return -1;
    }
    self->sfd = sfd;
    if (criware_803C0D94(sfd, MWSFLIB_SfdErrFunc, (u32)self)) {
        MWSFLIB_SetErrCode(-0x12F);
        MWSFSVM_Error("E0203262 MWSFCRE_ResetSfdHn: SFD_SetErrFn() failed.");
        return -1;
    }
    mwsfcre_AttachPicUsrBuf(self);
    return 0;
}


MWSFDPLY* criware_8039FF34(MwsfdCrePrm* prm) {
    MWSFDPLY* ply;

    if (gpMwPlyTraceCb != NULL) {
        char buf[0x200];

        sprintf(buf, "%ld, %ld, %ld, %ld, %ld, %ld, %p, %ld, %ld, %d, %ld, %ld, %p", prm->fmt,
                prm->maxBps, prm->width, prm->height, prm->numFrm, prm->maxStm, prm->work,
                prm->workSiz, prm->compoMode, prm->buffmt, prm->outerFrmPoolNum,
                prm->outerFrmPoolSiz, prm->outerFrmPoolPtr);
        if (gpMwPlyTraceCb != NULL) {
            sTraceCreateSofdec.entry.args[0].value = buf;
            gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceCreateSofdec.entry);
        }
    }
    ply = mwPlyCreateSofdec(prm);
    if (gpMwPlyTraceCb != NULL) {
        sTraceCreateSofdec.exit.args[0].value = ply;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceCreateSofdec.exit);
    }
    return ply;
}

/* Destroys a player, traced */
static void mwsfcre_Destroy(MWSFDPLY* self) {
    fn_803A537C(self);
    if (gpMwPlyTraceCb != NULL) {
        sTraceDestroy.entry.args[0].value = self;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceDestroy.entry);
    }
    mwply_Destroy(self);
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceDestroy.exit);
    }
    MWSFLIB_GetLibWorkPtr()->numPly--;
}

#pragma push
#pragma auto_inline off  // noinline-ok: retail keeps these helpers out of line; -inline noauto loses MWSFCRE_ResetSfdHn
/* Creates a full movie player in a free library slot: allocates the slot,
 * copies the user parameters in, then brings up the SFD core, ring buffers,
 * stream/sound handlers and tag/SFX layers. */
MWSFDPLY* mwPlyCreateSofdec(MwsfdCrePrm* prm) {
    MWSFDLibWork* lib;
    MWSFDPLY* ply;
    SfdHandle* sfd;
    void* stm;
    void* lsc;
    struct SFXHandle* sfx;
    s32 outA, outB, outC, outD, outE, outF;
    u32 hdr;
    s32 slot;
    s32 i;

    if (prm == NULL) {
        MWSFSVM_Error("E1122612 mwPlyCreateSofdec : cprm is NULL.");
        return NULL;
    }
    /* Validate mode and frame count; a single ok flag feeds both checks so
     * the second error path falls through to the same exit test. */
    {
        s32 ok = 1;
        if (prm->buffmt != 0 && prm->buffmt != 3) {
            MWSFSVM_Error("E3012102 Buffer format is invalid.");
            ok = 0;
        }
        if (prm->numFrm > 0xe) {   /* signed compare in retail */
            MWSFSVM_Error("E4110901 Number of frame pool exceeds 14.");
            ok = 0;
        }
        if (ok != 1) {
            return NULL;
        }
    }

    lib = MWSFLIB_GetLibWorkPtr();
    for (slot = 0; slot < 8; slot++) {
        ply = &lib->ply[slot];
        if (ply->enable != 1) {
            break;
        }
    }
    if (slot == 8) {
        MWSFLIB_SetErrCode(-0xb);
        MWSFSVM_Error("E4061801 mwPlyCreateSofdec: Number of MWPLY handles exceeds its maximum number.");
        return NULL;
    }

    {
        MWSFDLibWork* lib2 = MWSFLIB_GetLibWorkPtr();
        s32 ok = 0;
        if (prm->work == NULL) {
            if (lib2->mallocFn == NULL) {
                ok = -1;
            }
            if (lib2->freeFn == NULL) {
                ok = -1;
            }
        }
        if (ok == -1) {
            MWSFSVM_Error("E2053006 mwPlyCreateSofdec: Didn't set malloc/free func.");
            return NULL;
        }
    }

    if (ply != NULL) {
        memset(ply, 0, 0x690);
    }
    ply->heapTop = prm->work;
    ply->heapSiz = prm->workSiz;
    ply->heapPos = prm->work;
    ply->heapUsed = 0;
    criware_803A3B98(ply);
    for (i = 0; i < 32; i++) {
        ply->mallocAdr[i] = NULL;
    }
    ply->prm = *prm;
    if (mwsfcre_IsOuterFrmPoolUsed(prm) == 1) {
        ply->prm.numFrm = ply->prm.outerFrmPoolNum - 2;
    }

    sfd = mwsfcre_CreateSfd(ply, &ply->prm);
    ply->sfd = sfd;
    if (sfd == NULL) {
        MWSFSVM_Error("E2012 mwPlyCreate:can't create SFD");
        mwsfcre_Destroy(ply);
        return NULL;
    }

    mwsfcre_AttachPicUsrBuf(ply);
    mwsfcre_CalcWorkStmBuf(prm, &outA, &outB, &outC, &outD,
        &outE, &outF);
    MWSFCRE_SetCondSfd(ply, prm, lib->dispCycle, lib->dispLatency);

    ply->rbf = SJRBF_Create(ply->rbfBuf, ply->rbfSiz, ply->rbfExt);
    if (ply->rbf == NULL) {
        MWSFSVM_Error("E2013 mwPlyCreate:can't create SJ");
        mwsfcre_Destroy(ply);
        return NULL;
    }

    ply->uni = SJUNI_Create(1, ply->uniWork, ply->uniWorkSiz);
    if (ply->uni == NULL) {
        MWSFSVM_Error("E08102901 mwPlyCreate:can't create uniSJ");
        mwsfcre_Destroy(ply);
        return NULL;
    }

    ply->field_0x74 = outA;
    ply->field_0x54 = 1;
    ply->field_0x84 = 0;
    ply->stat = 0;
    ply->compoMode = prm->compoMode;
    ply->curCompoMode = prm->compoMode;
    if (SFD_GetSofdecHeader(sfd, 3, &hdr)) {
        ply->field_0x60 = 0;
    } else {
        ply->field_0x60 = hdr;
    }
    ply->field_0x88 = 1;
    ply->field_0x8c = 1;
    ply->field_0x90 = 0;
    ply->field_0x91 = 0;
    ply->field_0x92 = 0;
    ply->field_0x93 = 0;
    ply->field_0x78 = 0;
    MWSFSVR_SetHnMwplySvrFlg(ply, 0);
    MWSFSVR_SetHnSfdSvrFlg(ply, 0);
    ply->field_0x70 = 1;
    ply->field_0xa4 = 0;

    stm = MWSTM_Create(ply->rbf);
    ply->stm = stm;
    if (stm == NULL) {
        mwsfcre_Destroy(ply);
        return NULL;
    }

    MWSFPLY_SetFlowLimit(ply);
    lsc = LSC_Create(ply->rbf);
    ply->lsc = lsc;
    ply->field_0x94 = 0;
    LSC_SetStmHndl(lsc, ply->stm);
    if (mwsfcre_MallocCompoWork(ply) == -1) {
        mwsfcre_Destroy(ply);
        return NULL;
    }

    sfx = MWSFSFX_Create(ply->compoWork, ply->compoWorkSize,
        prm->width, prm->height);
    if (sfx == NULL) {
        MWSFSVM_Error("E201185 can't create SfxHn");
        mwsfcre_Destroy(ply);
        return NULL;
    }
    ply->sfx = sfx;
    MWSFSFX_SetCompoMode(ply, ply->prm.compoMode);

    ply->ainfSj = MWSFTAG_CreateAinfSj(ply);
    if (MWSFTAG_SetAinfSj(ply)) {
        MWSFSVM_Error("E201212 mwPlyCreate: can't set AddInfSJ");
        mwsfcre_Destroy(ply);
        return NULL;
    }

    MWSFTAG_InitTagInf(ply);
    MWSFFRM_InitSfhInfTable(ply);
    MWSFFRM_SetShfCbFn(ply);
    ply->enable = 1;
    ply->field_0x64c = 0;
    ply->field_0x63c = 0;
    ply->field_0x640 = 0;
    ply->field_0x644 = 0;
    ply->field_0x664 = 0;
    ply->field_0x660 = -1;
    ply->field_0x668 = 0;
    ply->field_0x66c = 0;
    ply->field_0x670 = 0;
    ply->field_0x674 = 0;
    lib->numPly++;
    return ply;
}
#pragma pop


s32 mwsfcre_MallocCompoWork(MWSFDPLY* self) {
    MwsfdCrePrm* prm = &self->prm;
    s32 size = MWSFSFX_CalcHnWorkSiz(prm->width, prm->height);
    u8* work = criware_803A3AE4(self, size);
    if (work == NULL) {
        MWSFSVM_Error("E2053003 not enough work: sfx_wk");
        criware_803A3A48(self);
        return -1;
    }
    self->compoWork = work;
    self->compoWorkSize = size;
    if (MWSFTAG_IsUseAinfSj(prm) == 1) {
        u8* ainf = criware_803A3AE4(self, MWSFCRE_AINF_SIZ);
        if (ainf == NULL) {
            MWSFSVM_Error("E2053004 not enough work: ainfsj_buf");
            criware_803A3A48(self);
            return -1;
        }
        self->ainfBuf = ainf;
        self->ainfBufSize = MWSFCRE_AINF_SIZ;
    } else {
        self->ainfBuf = NULL;
        self->ainfBufSize = 0;
    }
    return 0;
}


void criware_803A09B4(MWSFDPLY* self) { mwsfcre_Destroy(self); }


void mwply_Destroy(MWSFDPLY* self) {
    if (self == NULL) {
        return;
    }
    MWSFD_SetProhibitServer(1);
    mwSfdStopDec(self);
    self->enable = 0;
    MWSFD_SetProhibitServer(0);
    MWSFTAG_DestroyAinfSj(self);
    if (self->sfx != NULL) {
        MWSFSFX_Destroy(self->sfx);
    }
    if (self->lsc != NULL) {
        LSC_Destroy(self->lsc);
    }
    if (self->stm != NULL) {
        MWSTM_Destroy(self->stm);
    }
    if (self->rbf != NULL) {
        self->rbf->vtbl->Destroy(self->rbf);
    }
    if (self->uni != NULL) {
        self->uni->vtbl->Destroy(self->uni);
    }
    if (self->skg != NULL) {
        self->skg[0] = 0;
    }
    if (self->sfd != NULL) {
        if (SFD_Destroy(self->sfd)) {
            MWSFLIB_SetErrCode(-0x132);
            MWSFSVM_Error("E20010703E MWSFCRE_DestroySfd");
        }
    }
    MWSST_Destroy(&self->sst[0]);
    MWSST_Destroy(&self->sst[1]);
    criware_803A3A48(self);
    if (fn_803A7320(self)) {
        MWSFSVM_Error("E2053005 forgot free.");
    }
    memset(self, 0, 0x690);
    self->enable = 0;
}

// name-guess: retail strings E410251 / E7060501-3 name these header readers.
void* mwPlyGetHdrInfWithKey(void* sfd, u32 key, void* dst, u32 size) {
    if (sfd == NULL || dst == NULL || size == 0) {
        MWSFSVM_Error("E410251 mwPlyGetHdrInfWithKey: parameter is illigal.");
        return NULL;
    }
    return dst;
}

void* mwPlyGetHdrAudioDetail(void* sfd, void* dst, u32 size) {
    if (sfd == NULL) {
        MWSFSVM_Error("E7060501 mwPlyGetHdrAudioDetail(): NULL pointer");
        return NULL;
    }
    if (size < 4) {
        MWSFSVM_Error("E7060502 mwPlyGetHdrAudioDetail(): bsize is too small.");
        return NULL;
    }
    if (SFD_GetSofdecHeader(sfd, 3, (u32*)dst) != 0) {
        MWSFSVM_Error("E7060503 SFH_Create return NULL.");
        return NULL;
    }
    return dst;
}

void* mwPlyGetHdrInf(void* sfd, void* dst, u32 size) {
    if (sfd == NULL) {
        MWSFSVM_Error("E204161 mwPlyGetHdrInf(): NULL pointer");
        return NULL;
    }
    if (size < 4) {
        MWSFSVM_Error("E204162 mwPlyGetHdrInf(): bufsize error");
        return NULL;
    }
    return dst;
}


/* Cuts size bytes off the work area of the player */
u8* criware_803A0BA8(MWSFDPLY* self, u32 size) {
    u32 used = self->heapUsed + size;
    u8* ptr;

    if (used > self->heapSiz) {
        ptr = NULL;
    } else {
        ptr = self->heapPos;
        self->heapUsed = used;
        self->heapPos = ptr + size;
    }
    return ptr;
}

u8* criware_803A0BDC(s32 size) {
    MWSFDLibWork* lib = MWSFLIB_GetLibWorkPtr();

    return lib->mallocFn(lib->mallocObj, size);
}

void criware_803A0C1C(MWSFDPLY* self, u8* ptr) {}

void criware_803A0C20(u8* ptr) {
    MWSFDLibWork* lib = MWSFLIB_GetLibWorkPtr();

    lib->freeFn(lib->mallocObj, ptr);
}

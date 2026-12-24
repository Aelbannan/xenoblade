// mwsfdcre.c - creation and destruction of a movie player

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"

#define ALIGN16(n) (((n) + 15) / 16 * 16)
#define ALIGN32(n) (((n) + 31) / 32 * 32)

/* work of the SFX layer when additional information is read from the stream */
#define MWSFCRE_AINF_SIZ 0x20000

/* Work of the player that is being created.  Names from the JP map, except
 * sSfdWorkArea and pib, which the map does not name. */
s32 sSfdWorkArea = 0;
u8* sjb = NULL;   /* ring buffer of the reader */
/* Sizes from mwsfcre_CalcWorkStmBuf() and mwsfcre_CalcWorkFrmBuf() */
s32 sib = 0;      /* system stream */
s32 vib = 0;      /* video stream */
s32 aib = 0;      /* audio stream */
s32 pib = 0;      /* third elementary stream */
s32 adxibuf = 0;  /* ADXT input */
s32 adxwk = 0;    /* ADXT work */
s32 rfb = 0;      /* reference frames */
s32 tab = 0;      /* output frames */
/* No retained code uses what follows.  The JP map names mwsfd_sisjadr.  Of the
 * 0x8C bytes after it only the size is known: the type is a guess, and it may be
 * more than one variable. */
s32 mwsfd_sisjadr = 0;
s32 mwsfd_unreferenced[35] = {0}; /* name-guess */
s32 sSfdBufAlign = 0x800; /* name-guess: read size of the stream buffers */
extern SfdMpvPara sMpvInfo;
extern SfdAdxtPara sAdxtConfig;
extern SfdCreateCfg sSfdCondTblMode1;
extern SfdCreateCfg sSfdCondTblMode2;
extern SfdCreateCfg sSfdCondTblMode3;

extern void MWSFLIB_SfdErrFunc(void* obj, s32 err);

extern s32 MWSFSFX_CalcHnWorkSiz(s32 width, s32 height);
extern struct SFXHandle* MWSFSFX_Create(void* work, u32 size, s32 width, s32 height);
extern void MWSFSFX_Destroy(struct SFXHandle* sfx);
extern void MWSFSFX_SetCompoMode(MWSFDPLY* self, s32 mode);
extern s32 MWSFTAG_IsUseAinfSj(MwsfdCrePrm* prm);
extern SJ MWSFTAG_CreateAinfSj(MWSFDPLY* self);
extern void MWSFTAG_DestroyAinfSj(MWSFDPLY* self);

extern int sprintf(char* buf, const char* fmt, ...);
extern void* memset(void* dst, int val, size_t n);

s32 mwsfcre_IsOuterFrmPoolUsed(MwsfdCrePrm* prm);
MWSFDPLY* mwply_CreateSofdec(MwsfdCrePrm* prm); // name-guess: the body behind the traced API, like mwply_Destroy
s32 mwsfcre_MallocCompoWork(MWSFDPLY* self);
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
        s32 height;
        s32 width;
        s32 siz;

        width = prm->width;
        height = prm->height;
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
    s32 tabSiz;
    s32 rfbSiz;
    s32 adxwkSiz;
    s32 adxibufSiz;
    s32 pibSiz;
    s32 aibSiz;
    s32 vibSiz;
    s32 sibSiz;
    s32 stmSiz;
    s32 numFrm;
    s32 height;
    s32 width;
    s32 sfxSiz;
    s32 siz;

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
    mwsfcre_CalcWorkStmBuf(prm, &sibSiz, &vibSiz, &aibSiz, &pibSiz, &adxibufSiz, &adxwkSiz);
    if (mwsfcre_IsOuterFrmPoolUsed(prm) == 1) {
        rfbSiz = 0;
        tabSiz = 0;
    } else {
        numFrm = prm->numFrm;
        width = prm->width;
        height = prm->height;
        siz = mwsfcre_CalcFrmSizByFmt(width, height, prm->buffmt);
        rfbSiz = siz * 2;
        tabSiz = numFrm * siz;
    }
    stmSiz = (sibSiz + 0x40) + (vibSiz + aibSiz + pibSiz + 0x20);
    siz = stmSiz + rfbSiz + tabSiz + adxibufSiz + adxwkSiz + 0x5000;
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
        self->rbfBuf = sjb;
        self->rbfSiz = sib - sSfdBufAlign;
        self->rbfExt = sSfdBufAlign;
        break;
    case 2:
        *cfg = sSfdCondTblMode2;
        self->rbfBuf = sjb;
        self->rbfSiz = sib - 0x800;
        self->rbfExt = 0x800;
        break;
    case 3:
        *cfg = sSfdCondTblMode3;
        self->rbfBuf = sjb;
        self->rbfSiz = sib - sSfdBufAlign;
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
    s32 width = prm->width;
    s32 height = prm->height;

    sMpvInfo.field_0x00 = ALIGN32(width / 2);
    sMpvInfo.field_0x04 = height / 2;
    sMpvInfo.width = width;
    sMpvInfo.height = height;
    sMpvInfo.rfbAdr = NULL;
    sMpvInfo.field_0x14 = width;
    sMpvInfo.field_0x18 = height;
    sMpvInfo.numFrm = numFrm;
    sMpvInfo.frmAdr = NULL;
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

/* Key generator of the player: a handle placed on the work */
static s32* mwsfcre_CreateSkg(void* work) {
    s32* skg = (s32*)work;

    skg[0] = 1;
    return skg;
}

/* Allocates the memory of the decoder and creates it */
SfdHandle* mwsfcre_CreateSfd(MWSFDPLY* self, MwsfdCrePrm* prm) {
    SfdCreateCfg cfg;
    u8* tabBuf[16];
    u8* rfbBuf[2];
    u8* adxtBuf;
    u8* adxtWork;
    s32 numFrm = prm->numFrm;
    s32 width = prm->width;
    s32 height = prm->height;
    s32* skg;
    u8* bufs;
    u8* stm;
    s32 rfbErr;
    s32 tabErr;
    u8* picUsr;
    u8* work;
    u8* work4e0;
    u8* work100;
    s32 modeIdx;
    MwsfPicUsrBuf* pic;
    SfdHandle* sfd;

    mwsfcre_CalcWorkStmBuf(prm, &sib, &vib, &aib, &pib,
                           &adxibuf, &adxwk);
    mwsfcre_CalcWorkFrmBuf(prm, &rfb, &tab);
    bufs = criware_803A3AE4(self, vib + aib + pib + 0x20);
    stm = criware_803A3AE4(self, sib + 0x40);
    rfbErr = mwsfcre_MallocRfb(self, prm, rfbBuf);
    tabErr = mwsfcre_MallocTab(self, prm, tabBuf);
    if (mwsfcre_IsUseAdxt(prm->fmt) == 1) {
        adxtBuf = criware_803A3AE4(self, adxibuf);
        adxtWork = criware_803A3AE4(self, adxwk);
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

    sjb = (u8*)(((u32)stm + 0x3f) & ~0x3f);
    mwsfcre_SetMpvPara(prm, numFrm);
    sAdxtConfig.buf = adxtBuf;
    sAdxtConfig.work = adxtWork;
    criware_eu_803A29E0(prm->fmt, prm->field_0x40, &cfg, self);
    cfg.packSiz = sSfdBufAlign;
    if (vib != 0) {
        vib = vib - vib % sSfdBufAlign;
    }
    modeIdx = mwsfcre_CnvBufFmt(prm->buffmt);
    cfg.stmBuf = bufs;
    cfg.bufSiz[0] = vib;
    cfg.bufSiz[1] = aib;
    cfg.bufSiz[2] = pib;
    cfg.field_0x28 = sib;
    cfg.field_0x30 = numFrm;
    cfg.field_0x34 = prm->field_0x34;
    cfg.width = width;
    cfg.height = height;
    cfg.modeIdx = modeIdx;
    cfg.work = work;
    cfg.workSize = 0x4000;
    cfg.field_0x4c = 0;
    SFD_SetMpvParaTbl(&sMpvInfo, rfbBuf, tabBuf);
    if (prm->fmt == 1 || prm->fmt == 9) {
        SFD_SetAdxtPara(&sAdxtConfig);
    }

    sfd = SFD_Create(&cfg, NULL);
    if (sfd == NULL) {
        MWSFLIB_SetErrCode(-0x131);
        MWSFSVM_Error("E20010703C mwPlyCreateSofdec: create error");
        return NULL;
    }
    if (criware_803C0D94(sfd, MWSFLIB_SfdErrFunc, self) != 0) {
        MWSFLIB_SetErrCode(-0x12f);
        MWSFSVM_Error("E20010703D mwPlyCreateSofdec: set errcb");
        return NULL;
    }
    skg = mwsfcre_CreateSkg(skg);
    self->skg = skg;
    if (skg == NULL) {
        MWSFSVM_Error("E410142 mwPlyCreateSofdec: can't skghn.");
        return NULL;
    }
    self->fname = (char*)work100;
    self->fnameSiz = 0x100;
    pic = &self->picUsr;
    pic->buf = picUsr;
    pic->size = 0x800;
    pic->count = 0x40;
    self->picUsrTgt = pic;
    self->frmApi = 0;
    self->stopReq = 0;
    self->startObj = NULL;
    self->startFn = NULL;
    return sfd;
}

void mwsfcre_AttachPicUsrBuf(MWSFDPLY* self) {
    MwsfPicUsrBuf* pub = self->picUsrTgt;
    void* buf;
    s32 siz;
    s32 siz1;
    s32 numFrm;
    s32 use;
    s32 need;

    if (pub == NULL) {
        MWSFSVM_Error("E02120501 Internal Error: mwsfcre_AttachPicUsrBuf().");
        return;
    }
    numFrm = self->prm.numFrm;
    buf = pub->buf;
    siz = pub->size;
    siz1 = pub->count;
    need = (numFrm + 3) * siz1;
    if (siz < need) {
        MWSFSVM_Error("E02120502 mwsfcre_AttachPicUsrBuf(): usrdatbuf is short.");
        return;
    }
    use = MWSFD_GetUsePicUsr();
    if (use == 1) {
        SFD_SetPicUsrBuf(self->sfd, buf, numFrm + 3, siz1);
    }
}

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
    if (criware_803C0D94(sfd, MWSFLIB_SfdErrFunc, self)) {
        MWSFLIB_SetErrCode(-0x12F);
        MWSFSVM_Error("E0203262 MWSFCRE_ResetSfdHn: SFD_SetErrFn() failed.");
        return -1;
    }
    mwsfcre_AttachPicUsrBuf(self);
    return 0;
}


MWSFDPLY* mwPlyCreateSofdec(MwsfdCrePrm* prm) {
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
    ply = mwply_CreateSofdec(prm);
    if (gpMwPlyTraceCb != NULL) {
        sTraceCreateSofdec.exit.args[0].value = ply;
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceCreateSofdec.exit);
    }
    return ply;
}

/* Destroys a player, traced */
static void mwsfcre_Destroy(MWSFDPLY* self) {
    mwPlyRequestStop(self);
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

/* Creates a full movie player in a free library slot: allocates the slot,
 * copies the user parameters in, then brings up the SFD core, ring buffers,
 * stream/sound handlers and tag/SFX layers. */
MWSFDPLY* mwply_CreateSofdec(MwsfdCrePrm* prm) {
    MWSFDLibWork* lib;
    MWSFDPLY* ply;
    SfdHandle* sfd;
    void* stm;
    void* lsc;
    struct SFXHandle* sfx;
    s32 outA, outB, outC, outD, outE, outF;
    u8* hdr;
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
        ply->field_0x60 = NULL;
    } else {
        ply->field_0x60 = hdr;
    }
    ply->videoSw = 1;
    ply->audioSw = 1;
    ply->linkSw = 0;
    ply->linkEnd = 0;
    ply->pause = 0;
    ply->field_0x93 = 0;
    ply->sleepFlg = 0;
    MWSFSVR_SetHnMwplySvrFlg(ply, 0);
    MWSFSVR_SetHnSfdSvrFlg(ply, 0);
    ply->field_0x70 = 1;
    ply->skipFrmCnt = 0;

    stm = MWSTM_Create(ply->rbf);
    ply->stm = stm;
    if (stm == NULL) {
        mwsfcre_Destroy(ply);
        return NULL;
    }

    MWSFPLY_SetFlowLimit(ply);
    lsc = LSC_Create(ply->rbf);
    ply->lsc = lsc;
    ply->entryNum = 0;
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
    ply->lpStat = 0;
    ply->lpSw = 0;
    ply->lpStart = 0;
    ply->lpRestart = 0;
    ply->lpCnt = 0;
    ply->lpTime = -1;
    ply->field_0x668 = 0;
    ply->cycleFrmOut = 0;
    ply->field_0x670 = 0;
    ply->field_0x674 = 0;
    lib->numPly++;
    return ply;
}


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


void mwPlyDestroy(MWSFDPLY* self) { mwsfcre_Destroy(self); }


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
    if (SFD_GetSofdecHeader(sfd, 3, (u8**)dst) != 0) {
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

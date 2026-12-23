// Current frame of a player and its frame information, Sofdec header records.
// libs/CriWare/src/sofdec/mwply/mwsfdfrm.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfh/sfh_types.h"

s32 UTY_MulDiv(s32 a, s32 b, s32 c);
s32 SUD_AnalyTypeDivField(const char* buf, s32 len);
void SUD_SearchSudDat(char* data, s32 len, char** sud, s32* sudLen);

#define MWSFFRM_VIDEO_ID 0xE0
#define MWSFFRM_AUDIO_ID 0xC0

void mwl_convFrmInfFromSFD(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out);
void mwsffrm_SetPicUsrInf(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out);
void mwsffrm_SetSudDatInf(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out);
void mwsffrm_CallbackAnalyzeSofdecHeader(void* arg, u8* header, s32 size);
void mwsffrm_AnalyAudioInfo(MWSFDPLY* self, SFHContext* sfh);
void mwsffrm_ChangeSettingSyncPlayback(MWSFDPLY* self);
void criware_8039CD7C(SFHContext* sfh, s32* w, s32* h, s32* netW, s32* netH);

// name-guess: these public mwPly entry points are named by their error
// strings; the parameter lists and checks below are inferred from the
// neighbouring playback APIs. MWLD dead-strips them from the game link.
void mwPlySetFrmSync(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E1122629 mwPlySetFrmSync: handle is invalid.");
}

void mwPlyGetFrmSync(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E2010801 mwPlyGetFrmSync: handle is invalid.");
}

void mwPlyGetFrm(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E410131 mwPlyGetFrm: handle is invalid.");
}

static void mwsffrm_ChkFrmApi(MWSFDPLY* self) {
    if (self->frmApi == 0) {
        self->frmApi = 1;
    } else if (self->frmApi != 1) {
        MWSFSVM_Error("E4110902 Don't use another type get/rel frame API together.");
    }
}

static inline s32 mwsffrm_IsNextFrmReady(MWSFDPLY* self) {
    SfdHandle* sfd;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122618 mwPlyIsNextFrmReady: handle is invalid.");
        return 0;
    }
    sfd = mwPlyGetSfdHn(self);
    if (sfd == NULL) return 0;
    return SFD_IsNextFrmReady(sfd);
}

static void mwsffrm_SetPicAtr(MWSFDPLY* self, SfdFrmInfo* info) {
    self->picStruct = info->field_0x58;
    self->chromaFmt = info->field_0x5c;
    self->field_0xb0 = info->field_0x6c;
    self->field_0xb4 = info->field_0x6d;
    self->field_0xb8 = info->field_0x6e;
    self->chromaPosX = info->field_0x3c;
    self->chromaPosY = info->field_0x40;
    self->field_0xc4 = 0;
}

void mwPlyGetCurFrm(MWSFDPLY* self, MwlSfdFrmInf* frm) {
    SfdFrmInfo* info;
    s32 zmax;
    s32 zmin;
    SfdHandle* sfd;
    s32 i;
    s32 num;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122614 mwPlyGetCurFrm: handle is invalid.");
        memset(frm, 0, sizeof(MwlSfdFrmInf));
        frm->bufAdr = NULL;
        return;
    }
    mwsffrm_ChkFrmApi(self);
    sfd = mwPlyGetSfdHn(self);
    if (sfd == NULL) {
        memset(frm, 0, sizeof(MwlSfdFrmInf));
        frm->bufAdr = NULL;
        return;
    }

    SFD_GetFrm(sfd, &info);
    if (info != NULL && self->field_0x70 == 0) {
        num = self->prm.numFrm;
        for (i = 0; i < num; i++) {
            if (mwsffrm_IsNextFrmReady(self) != 1) break;
            SFD_RelFrm(sfd, info);
            self->skipFrmCnt++;
            SFD_GetFrm(sfd, &info);
        }
    }
    if (info != NULL) {
        self->getFrmCnt++;
        self->curFrm = info;
        mwsffrm_SetPicAtr(self, info);
        mwl_convFrmInfFromSFD(self, info, frm);
        frm->field_0x04 = frm->field_0x2c;
        self->frmIdx = frm->field_0x38;
        if (self->tagState < frm->field_0x38) {
            MWSFTAG_UpdateTagInf(self);
        }
        self->tagState = frm->field_0x38;
        if (MWSFD_IsColAdjFile(self, frm->field_0x38) == 1) {
            frm->colAdjType = 6;
        } else if (MWSFD_IsColAdjFrame(self, frm) == 1) {
            frm->colAdjType = 2;
        } else {
            frm->colAdjType = 1;
        }
        MWSFD_GetZfrmRange(self, frm, &zmin, &zmax);
        frm->zmin = zmin;
        frm->zmax = zmax;
    } else {
        frm->bufAdr = NULL;
    }
}

s32 mwPlyIsNextFrmReady(MWSFDPLY* self) { return mwsffrm_IsNextFrmReady(self); }

void mwl_convFrmInfFromSFD(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out) {
    /* Local declaration order drives MWCC's callee-saved register colours:
     * first colorable local -> r14, then r18..r31 (params keep r15-r17).
     * Retail: f0c/r14, sfd/r18, picH/r19, picW/r20, frmIdx/r21, f28/r22,
     * f24/r23, f30/r24, frmCnt/r25, f34/r26, picH0/r27, picW0/r28,
     * frmKind/r29, picKind/r30, res1/r31.  The four stack locals keep
     * slots 0x08/0x0c/0x10/0x14 in declaration order. */
    s32 fps;      /* 0x08: SFD_GetFps output */
    u8* f20;      /* 0x0c: info->picBuf */
    s32 f08;      /* 0x10: info->field_0x08 */
    s32 res2;     /* 0x14 */
    s32 f0c;      /* r14: info->field_0x0c */
    SfdHandle* sfd; /* r18 */
    s32 picKind;  /* r19: info->codecId (colored in reverse decl order) */
    s32 frmKind;  /* r20: info->field_0x10 */
    s32 picW0;    /* r21: info->field_0x00 */
    s32 picH0;    /* r22: info->field_0x04 */
    s32 f34;      /* r23: info->field_0x34 */
    s32 frmCnt;   /* r24: info->timeUnit */
    s32 f30;      /* r25: info->field_0x30 */
    s32 f24;      /* r26: info->field_0x24 */
    s32 f28;      /* r27: info->field_0x28 */
    s32 frmIdx;   /* r28: info->field_0x2c */
    s32 picW;     /* r29 */
    s32 picH;     /* r30 */
    s32 res1;     /* r31 */
    char* sud0;
    s32 sud1;
    s32 useFrm;
    s32 useFrm2;  /* phase-2 flag: retail reuses r18 here via range split */
    s32 fps2;
    s32 mul;
    s32 v58;
    s32 fx;

    sfd = self->sfd;
    f20 = info->picBuf;
    switch (info->codecId) {
    case 1: picKind = 1; break;
    case 2: picKind = 2; break;
    case 3: picKind = 3; break;
    default: picKind = 3; break;
    }
    picW0 = info->field_0x00;
    picH0 = info->field_0x04;
    f08 = info->field_0x08;
    f0c = info->field_0x0c;
    switch (info->field_0x10) {
    case 1: frmKind = 1; break;
    case 2: frmKind = 2; break;
    case 3: frmKind = 3; break;
    case 4: frmKind = 4; break;
    default:
        MWSFSVM_Error("E05111910 mwl_convPtypeFromSFD : Invalid Ptype");
        frmKind = 1;
        break;
    }

    f34 = info->field_0x34;
    frmCnt = info->timeUnit;
    f30 = info->field_0x30;
    frmIdx = info->field_0x2c;
    f24 = info->field_0x24;
    f28 = info->field_0x28;

    if (SFD_GetFps(sfd, &fps) != 0) {
        MWSFSVM_Error("E201301 MWSFD: GetFps failed.");
    }

    /* 29.97 fps is stored as 30*999 = 29970, i.e. a multiple of 999; the
     * drop-frame conversion then uses a 1001-frame multiplier.  T3 re-tests
     * fps2 (a distinct IR value) so MWCC does not CSE it with T1's test. */
    fps2 = fps;
    if (fps % 999 == 0 && frmCnt % 999 != 0) {
        if (fps2 % 999 == 0) {
            mul = 1001;
            fps2 = (fps / 999) * 1000;
        } else {
            mul = 1000;
        }
    } else {
        mul = 1000;
    }
    res1 = UTY_MulDiv(f34, fps2, frmCnt * mul);

    fps2 = fps;
    if (fps % 999 == 0 && frmCnt % 999 != 0) {
        if (fps2 % 999 == 0) {
            mul = 1001;
            fps2 = (fps / 999) * 1000;
        } else {
            mul = 1000;
        }
    } else {
        mul = 1000;
    }
    res2 = UTY_MulDiv(f30, fps2, frmCnt * mul);

    useFrm = 0;
    if (self->frmFx[frmIdx % 8].state == 1) {
        picW = self->frmFx[frmIdx % 8].picW;
        picH = self->frmFx[frmIdx % 8].picH;
        if (picW == 0 || picH == 0) {
            picW = picW0;
            picH = picH0;
        } else {
            useFrm = 1;
        }
    } else {
        picW = picW0;
        picH = picH0;
    }

    /* Composition-mode dependent picture-size fixups. */
    if (mwPlyFxGetCompoMode(self) == 0x11) {
        fx = MWSFD_GetFxType(self, self->frmIdx);
        if (fx == 0x51 || fx == 0x61) fx = 0x41;
        if (fx == 0x21 && useFrm != 0) {
            picH = picH * 2;
        }
    } else if (mwPlyFxGetCompoMode(self) == 0x21) {
        if (useFrm == 0) {
            picH = picH / 2;
        }
    } else if (mwPlyFxGetCompoMode(self) == 0) {
        fx = MWSFD_GetFxType(self, self->frmIdx);
        if (fx == 0x51 || fx == 0x61) fx = 0x41;
        if (fx == 0x21 && useFrm == 0) {
            picH = picH / 2;
        }
    }

    out->bufAdr = f20;
    out->bufFmt = picKind;
    out->width = picW0;
    out->height = picH0;
    out->field_0x14 = picW;
    out->field_0x18 = picH;
    out->field_0x1c = f08;
    out->field_0x20 = f0c;
    out->field_0x24 = frmKind;
    out->field_0x28 = fps;
    out->field_0x2c = res1;
    out->field_0x30 = f34;
    out->field_0x34 = frmCnt;
    out->field_0x38 = frmIdx;
    out->field_0x3c = res2;
    out->field_0x40 = f30;
    out->field_0x44 = f24;
    out->field_0x48 = f28;
    self->field_0x684 = f34;
    self->field_0x688 = frmCnt;
    self->field_0x68c = res1;
    mwsffrm_SetPicUsrInf(self, info, out);
    mwsffrm_SetSudDatInf(self, info, out);

    v58 = info->field_0x58;
    useFrm2 = 0;
    sud1 = out->sudLen;
    sud0 = out->sudDat;
    /* Retail layout: unsigned range test, then v58==3 ladder; the two
     * trivial cases share one tail block. */
    switch (v58) {
    case 3:
        if (info->field_0x6c == 0) {
            useFrm2 = 2;
        }
        break;
    case 1:
    case 2:
        useFrm2 = 2;
        break;
    default:
        MWSFSVM_Error("E301271 mwsffrm_DecideFrmType() : Invalid Pstruct");
        break;
    }
    if (MWSFD_GetUsePicUsr() == 1 && SUD_AnalyTypeDivField(sud0, sud1) == 1) {
        useFrm2 = 2;
    }
    out->field_0x54 = useFrm2;
    memcpy(out->field_0x68, &info->field_0x48, 0x38);
}

// name-guess: message owners and checks inferred from the error text.
void mwl_convPtypeToSFD(s32 ptype) {
    if (ptype < 0) MWSFSVM_Error("E05111911 mwl_convPtypeToSFD : Invalid Ptype");
}

void mwPlyRelFrm(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E410132 mwPlyRelFrm: handle is invalid.");
}

void mwsffrm_SetPicUsrInf(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out) {
    u8* adr = info->picUsr->adr;
    s32 siz = info->picUsr->siz;
    MwsfPicUsrBuf* own = &self->picUsr;
    MwsfPicUsrBuf* tgt = self->picUsrTgt;

    if (MWSFD_GetUsePicUsr() != 1) {
        out->picUsr = NULL;
        out->picUsrSiz = 0;
        return;
    }
    if (tgt == own) {
        out->picUsr = NULL;
        out->picUsrSiz = 0;
        return;
    }
    if (adr != NULL && siz > 4) {
        adr += 4;
        siz -= 4;
    }
    out->picUsr = adr;
    out->picUsrSiz = siz;
}

void mwsffrm_SetSudDatInf(MWSFDPLY* self, SfdFrmInfo* info, MwlSfdFrmInf* out) {
    char* sud = NULL;
    s32 sudLen = 0;
    char* adr = (char*)info->picUsr->adr;
    s32 siz = info->picUsr->siz;

    out->sudDat = NULL;
    out->sudLen = 0;
    if (adr != NULL && siz > 4) {
        SUD_SearchSudDat(adr + 4, siz - 4, &sud, &sudLen);
    }
    if (sud != NULL && sudLen > 0) {
        out->sudDat = sud;
        out->sudLen = sudLen;
    }
}

void mwPlyCalcYccPlane(u8* bufAdr, s32 width, s32 height, MwsfdYccPlane* out) {
    SfdYccPlane ycc;

    SFD_CalcYccPlane(bufAdr, width, height, &ycc);
    out->y = ycc.y;
    out->cb = ycc.cb;
    out->cr = ycc.cr;
    out->ypitch = ycc.ypitch;
    out->cbpitch = ycc.cpitch;
    out->crpitch = ycc.cpitch;
}

void mwPlyRelCurFrm(MWSFDPLY* self) {
    SfdFrmInfo* curFrm;
    s32 getCnt;
    s32 relCnt;
    SfdHandle* sfd;

    if (MWSFD_IsEnableHndl(self) != 1) {
        MWSFSVM_Error("E1122615 mwPlyRelCurFrm: handle is invalid.");
        return;
    }
    curFrm = self->curFrm;
    getCnt = self->getFrmCnt;
    relCnt = self->relFrmCnt;
    mwsffrm_ChkFrmApi(self);
    sfd = mwPlyGetSfdHn(self);
    if (getCnt > relCnt) {
        SFD_RelFrm(sfd, curFrm);
        self->getFrmCnt = ++self->relFrmCnt;
    }
}

// name-guess: message owners and checks inferred from the error text.
void mwPlyGetNextPicUsr(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E3122201 mwPlyGetNextPicUsr: handle is invalid.");
}

void mwPlyGetNumSkipDisp(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E202231 mwPlyGetNumSkipDisp: handle is invalid.");
}

s32 mwPlyGetTotalFrmNum(MWSFDPLY* self) {
    MwlSfdFrame* ent = &self->frmFx[self->frmIdx % 8];

    if (ent->state != 1) return 0;
    return ent->maxFrmNum;
}

void MWSFFRM_InitSfhInfTable(MWSFDPLY* self) {
    s32 i;

    self->sfhCnt = 0;
    self->frmIdx = 0;
    self->sfhWrIdx = 0;
    for (i = 0; i < 8; i++) {
        self->frmFx[i].state = 0;
        self->frmFx[i].sfhNo = 0;
        self->frmFx[i].colAdj = 0;
        self->frmFx[i].colAdjFile = 0;
        self->frmFx[i].maxFrmNum = 0;
        self->frmFx[i].fxType = 0x11;
    }
    self->audInfEnable = 0;
    for (i = 0; i < 32; i++) {
        self->audInf[i].used = 0;
        self->audInf[i].codec = 0;
        self->audInf[i].chNum = 0;
        self->audInf[i].smpHz = 0;
    }
}

void MWSFFRM_SetShfCbFn(MWSFDPLY* self) {
    SFD_SetSfdHeaderFn(self->sfd, mwsffrm_CallbackAnalyzeSofdecHeader, self);
}

/* E7060504: another user of SFH_Create() between mwPlyGetNumSkipDisp and here, dead-stripped */
void mwPlyCreateSfh(void) { MWSFSVM_Error("E7060504 SFH_Create return NULL."); }

static s32 mwsffrm_IsColType(SFHContext* sfh, s32 type) {
    s32 exist;
    s32 colType;
    s32 ret = 0;

    if (SFH_IsExistStmId(sfh, MWSFFRM_VIDEO_ID, &exist) != 1 || exist != 1) {
        ret = 0;
    } else if (SFH_AnlyFtrColType(sfh, MWSFFRM_VIDEO_ID, &colType) != 1) {
        ret = 0;
    } else if (colType == type) {
        ret = 1;
    }
    return ret;
}

static s32 mwsffrm_GetMaxFrmNum(SFHContext* sfh) {
    s32 num;

    if (SFH_AnlyMaxFrmNum(sfh, &num) != 1) return -1;
    return num;
}

static s32 mwsffrm_GetFxType(SFHContext* sfh) {
    s32 type;

    if (SFH_AnlyFtrFxType(sfh, MWSFFRM_VIDEO_ID, &type) != 1) return 0x11;
    switch (type) {
    case 1: return 0x21;
    case 3: return 0x51;
    case 6: return 0x61;
    default: return 0x11;
    }
}

static s32 mwsffrm_GetBitRate(SFHContext* sfh) {
    s32 rate;

    if (SFH_AnlyByteRate(sfh, &rate) != 1) return 0;
    return rate * 8;
}

static s32 mwsffrm_GetMaxPicSiz(SFHContext* sfh) {
    s32 siz;

    if (SFH_AnlyMaxPicSiz(sfh, &siz) != 1) return 0;
    return siz;
}

static s64 mwsffrm_GetDiffTime(SFHContext* sfh) {
    s64 time;

    if (SFH_AnlyDiffTime(sfh, &time) != 1) {
        time = 0;
    }
    return time;
}

void mwsffrm_CallbackAnalyzeSofdecHeader(void* arg, u8* header, s32 size) {
    MWSFDPLY* self = arg;
    SFHContext work;
    s64 diffTime;
    s32 valid;
    s32 elemW, elemH, netW, netH;
    s32 maxPicSiz;
    s32 bitRate;
    s32 fxType;
    s32 maxFrmNum;
    s32 colAdjFile;
    s32 colAdj;
    SFHContext* sfh;
    MwlSfdFrame* ent;

    self->sfhCnt++;
    if (size < 0x800 || header == NULL) return;
    sfh = SFH_Create(header, size, &work);
    if (sfh == NULL) {
        MWSFSVM_Error("E7060505 SFH_Create return NULL.");
        return;
    }
    if (SFH_IsSfdHeader(sfh, &valid) != 1 || valid != 1) {
        SFH_Destroy(sfh);
        return;
    }

    colAdj = mwsffrm_IsColType(sfh, 3);
    colAdjFile = mwsffrm_IsColType(sfh, 9);
    maxFrmNum = mwsffrm_GetMaxFrmNum(sfh);
    fxType = mwsffrm_GetFxType(sfh);
    bitRate = mwsffrm_GetBitRate(sfh);
    maxPicSiz = mwsffrm_GetMaxPicSiz(sfh);
    criware_8039CD7C(sfh, &elemW, &elemH, &netW, &netH);
    diffTime = mwsffrm_GetDiffTime(sfh);
    mwsffrm_AnalyAudioInfo(self, sfh);

    ent = &self->frmFx[self->sfhWrIdx];
    ent->sfhNo = self->sfhCnt - 1;
    ent->colAdj = colAdj;
    ent->colAdjFile = colAdjFile;
    ent->maxFrmNum = maxFrmNum;
    ent->fxType = fxType;
    ent->bitRate = bitRate;
    ent->maxPicSiz = maxPicSiz;
    ent->elemW = elemW;
    ent->elemH = elemH;
    ent->picW = netW;
    ent->picH = netH;
    ent->diffTime = diffTime;
    ent->state = 1;
    self->sfhWrIdx = (self->sfhWrIdx + 1) % 8;
    SFH_Destroy(sfh);
}

// name-guess: message owners and checks inferred from the error text.
void mwPlyGetNumRemainFrm(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E409171 mwPlyGetNumRemainFrm: handle is invalid.");
}

void mwPlyGetPlayingHdrInf(MWSFDPLY* self) {
    if (MWSFD_IsEnableHndl(self) != 1) MWSFSVM_Error("E602201 mwPlyGetPlayingHdrInf: handle is invalid.");
}

static s32 mwsffrm_CnvAudCodec(s32 codec) {
    switch (codec) {
    case 1: return 1;
    case 2:
    case 3:
    case 4:
    case 5: return 2;
    case 6: return 3;
    case 7: return 4;
    case 8: return 5;
    default: return 0;
    }
}

void mwsffrm_AnalyAudioInfo(MWSFDPLY* self, SFHContext* sfh) {
    u8 id;
    MwsfSndInf* ent;
    u32 i;
    s32 exist;
    s32 codec;
    s32 chNum;
    s32 smpHz;

    if (self->audInfEnable == 1) return;
    for (i = 0; i < 32; i++) {
        id = i + MWSFFRM_AUDIO_ID;
        ent = &self->audInf[(u8)i];
        ent->used = 0;
        ent->codec = 0;
        ent->chNum = 0;
        ent->smpHz = 0;
        if (SFH_IsExistStmId(sfh, id, &exist) == 1 && exist == 1) {
            ent->used = 1;
            if (SFH_AnlyElemCodecAud(sfh, id, &codec) == 1) {
                ent->codec = mwsffrm_CnvAudCodec(codec);
            }
            if (SFH_AnlyElemChNum(sfh, id, &chNum) == 1) {
                ent->chNum = chNum;
            }
            if (SFH_AnlyElemSmpHz(sfh, id, &smpHz) == 1) {
                ent->smpHz = smpHz;
            }
        }
    }
    self->audInfEnable = 1;
    mwsffrm_ChangeSettingSyncPlayback(self);
}

void mwsffrm_ChangeSettingSyncPlayback(MWSFDPLY* self) {
    SfdHandle* hn;
    s32 mode1;
    s32 mode2;
    s32 ch1;
    s32 flag;
    s32 ch2;
    s32 found;
    s32 i;
    hn = mwPlyGetSfdHn(self);
    mode1 = 0;
    ch1 = -1;
    if (self->sst[0].state == 1) {
        if (self->sst[0].enable == 1) {
            ch1 = self->sst[0].ch;
            if (self->audInf[ch1].used == 1) {
                if (self->audInf[ch1].codec == 5) {
                    MWSFD_SetSstCh(self, 0, ch1);
                    mode1 = 1;
                }
            }
            if (mode1 != 1) {
                ch1 = -1;
                criware_803A326C(self, 0);
            }
        }
    }
    mode2 = 0;
    ch2 = -1;
    if (self->sst[1].state == 1) {
        if (self->sst[1].enable == 1) {
            ch2 = self->sst[1].ch;
            if (self->audInf[ch2].used == 1) {
                MWSFD_SetSstCh(self, 1, ch2);
                mode2 = 1;
            }
            if (mode2 != 1) {
                ch2 = -1;
                criware_803A326C(self, 1);
            }
        }
    }
    flag = 0;
    SFD_GetCond(hn, 30, &found);
    if (found == -1) {
        for (i = 0; i < 32; i++) {
            if (self->audInf[i].used == 1) {
                if (i != ch1 && i != ch2) {
                    found = i;
                    break;
                }
            }
        }
    }
    if (found != -1 && found != ch1 && found != ch2) {
        s32 st = self->audInf[found].codec;
        if (st == 1) {
            flag = 1;
        }
        if (st == 2) {
            if ((s32)hn->audStereoStat == 1) {
                flag = 1;
            }
        }
        if (st == 0) {
            if ((s32)hn->audNoChanStat == 1) {
                flag = 1;
            }
        }
    }
    if (flag == 0) {
        MWSFD_SetAudioSw(self, 0);
    }
    if (mode1 == 1 || mode2 == 1) {
        MWSFD_SetCond(self, 67, 0);
    }
}

void criware_8039CD7C(SFHContext* sfh, s32* w, s32* h, s32* netW, s32* netH) {
    s32 stm;
    s32 sz;
    s32 rate;
    *w = 0;
    *h = 0;
    *netW = 0;
    *netH = 0;
    if (SFH_IsExistStmId(sfh, 0xE0, &stm) != 1 || stm != 1) {
        return;
    }
    if (SFH_AnlyElemPicSz(sfh, 0xE0, &sz, &rate) == 1) {
        *w = sz;
        *h = rate;
        if (SFH_AnlyFtrNetWidth(sfh, 0xE0, &sz) != 0) {
            *netW = sz;
        }
        if (SFH_AnlyFtrNetHeight(sfh, 0xE0, &rate) != 0) {
            *netH = rate;
        }
    }
}

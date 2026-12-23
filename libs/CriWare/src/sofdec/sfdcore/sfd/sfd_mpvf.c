// Decompiled CriWare Sofdec SFMPVF (MPV video frame hand-off).
#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"

u32 SFSET_GetCond(void* self, u32 idx);
s32 SFTIM_IsGetFrmTime(void* self, void* frm);
s32 SFTIM_ExecCyclicFrameOutput(void* self);

SfdMpvPara sfmpv_para;
u8* sfmpv_rfb_adr_tbl[2];
u8* sfmpv_ta_adr_tbl[16];
u8* sfmpv_picusr_pbuf;
s32 sfmpv_picusr_bufnum;
s32 sfmpv_picusr_buf1siz;

void* memset(void* dst, int val, size_t n);
void* memcpy(void* dst, const void* src, size_t n);

void SFMPVF_InitPool(void) {
    memset(&sfmpv_para, 0, sizeof(sfmpv_para));
    memset(sfmpv_rfb_adr_tbl, 0, sizeof(sfmpv_rfb_adr_tbl));
    memset(sfmpv_ta_adr_tbl, 0, sizeof(sfmpv_ta_adr_tbl));
}

void SFD_SetMpvParaTbl(SfdMpvPara* para, u8** rfb, u8** ta) {
    s32 i;

    sfmpv_para = *para;
    sfmpv_para.rfbAdr = NULL;
    sfmpv_para.frmAdr = NULL;
    sfmpv_rfb_adr_tbl[0] = (u8*)(((u32)rfb[0] + 0x1F) & ~0x1F);
    sfmpv_rfb_adr_tbl[1] = (u8*)(((u32)rfb[1] + 0x1F) & ~0x1F);
    for (i = 0; i < 16; i++) {
        if (i < para->numFrm) {
            sfmpv_ta_adr_tbl[i] = (u8*)(((u32)ta[i] + 0x1F) & ~0x1F);
        } else {
            sfmpv_ta_adr_tbl[i] = NULL;
        }
    }
}

s32 sfmpvf_CheckMpvPara(void* self) {
    s32 nfrm = sfmpv_para.numFrm;
    s32 i;

    if (nfrm < 1 || nfrm > 16) {
        return -1;
    }
    if (sfmpv_para.rfbAdr == NULL || sfmpv_para.frmAdr == NULL) {
        for (i = 0; i < 2; i++) {
            if (sfmpv_rfb_adr_tbl[i] == NULL) {
                return -1;
            }
        }
        for (i = 0; i < nfrm; i++) {
            if (sfmpv_ta_adr_tbl[i] == NULL) {
                return -1;
            }
        }
    }
    return 0;
}

s32 SFLIB_SetErr(void* h, u32 err_code);
s32 SFLIB_CheckHn(void* h);
extern void SFLIB_LockCs(void* cs);
extern void SFLIB_UnlockCs(void* cs);
extern SfdFrame* SFMPVF_HoldFrm(SfdHandle* self);

s32 SFMPVF_ReadGlobalMpvPara(SfdHandle* self) {
    if (sfmpvf_CheckMpvPara(self) != 0) {
        return SFLIB_SetErr(0, 0xff000f15);
    }
    self->para.para = sfmpv_para;
    memcpy(self->para.rfbAdr, sfmpv_rfb_adr_tbl, sizeof(sfmpv_rfb_adr_tbl));
    memcpy(self->para.frmAdr, sfmpv_ta_adr_tbl, sizeof(sfmpv_ta_adr_tbl));
    return 0;
}

void SFMPVF_WriteGlobalMpvPara(SfdHandle* self) {
    sfmpv_para = self->para.para;
    memcpy(sfmpv_rfb_adr_tbl, self->para.rfbAdr, sizeof(sfmpv_rfb_adr_tbl));
    memcpy(sfmpv_ta_adr_tbl, self->para.frmAdr, sizeof(sfmpv_ta_adr_tbl));
    sfmpv_picusr_pbuf = self->picUsr.buf;
    sfmpv_picusr_bufnum = self->picUsr.bufNum;
    sfmpv_picusr_buf1siz = self->picUsr.buf1Siz;
}

void SFD_CalcYccPlane(u8* base, s32 width, s32 height, SfdYccPlane* ycc) {
    s32 w = (width + 15) / 16 * 16;
    s32 ypitch = (w + 31) / 32 * 32;
    s32 cpitch = (w / 2 + 31) / 32 * 32;
    s32 h = (height + 15) / 16 * 16;

    ycc->y = base;
    ycc->ypitch = ypitch;
    ycc->cpitch = cpitch;
    ycc->cb = base + h * ypitch;
    ycc->cr = ycc->cb + (h / 2) * cpitch;
}

s32 sfmpvf_SetPicUsrBuf(SfdHandle* self, u8* buf, s32 bufNum, s32 buf1Siz);

s32 SFD_SetPicUsrBuf(SfdHandle* self, u8* buf, s32 bufNum, s32 buf1Siz) {
    if (SFLIB_CheckHn(self) != 0) {
        return SFLIB_SetErr(0, 0xff000185);
    }
    return sfmpvf_SetPicUsrBuf(self, buf, bufNum, buf1Siz);
}

s32 SFMPVF_ResetPicUsrBuf(SfdHandle* self) {
    return sfmpvf_SetPicUsrBuf(self, sfmpv_picusr_pbuf, sfmpv_picusr_bufnum, sfmpv_picusr_buf1siz);
}

s32 sfmpvf_SetPicUsrBuf(SfdHandle* self, u8* buf, s32 bufNum, s32 buf1Siz) {
    SfdPicUsrBuf* usr = &self->picUsr;
    s32 i;

    if (buf == NULL || bufNum == 0 || buf1Siz == 0) {
        for (i = 0; i < 37; i++) {
            ((u32*)usr)[i] = 0;
        }
        return 0;
    }
    if (bufNum < self->field_0x0030 + 3) {
        return SFLIB_SetErr(self, 0xff000f1d);
    }
    {
        u8* cur = buf + buf1Siz;
        usr->buf = buf;
        usr->bufNum = bufNum;
        usr->buf1Siz = buf1Siz;
        usr->decBuf = buf;
        usr->decSiz = 0;
        for (i = 0; i < (bufNum - 1 >= 16 ? 16 : bufNum - 1); i++) {
            usr->band[i].adr = cur;
            usr->band[i].siz = 0;
            cur += buf1Siz;
        }
    }
    return 0;
}

void SFMPVF_InitPicUsr(SfdPicUsrBuf* usr) {
    s32 i;

    for (i = 0; i < 37; i++) ((u32*)usr)[i] = 0;
}

typedef void (*SFMPVF_ReadCb)(SfdHandle*, SfdFrame*, SfdFrmInfo*);

static SfdVfrm* sfmpvf_SearchVfrm(SfdHandle* self, SfdFrame* frm) {
    SfdFrame* p = self->frames;
    s32 i;

    for (i = 0; i < self->frameCount; i++, p++) {
        if (p == frm) {
            return &self->vfrm[i];
        }
    }
    return NULL;
}

static SfdVfrm* sfmpvf_SearchVfrmAdd(SfdHandle* self, SfdFrame* frm) {
    s32 i;
    SfdFrame* p = self->frames;

    for (i = 0; i < self->frameCount; i++, p++) {
        if (p == frm) {
            return &self->vfrm[i];
        }
    }
    return NULL;
}

s32 SFMPVF_GetRead(SfdHandle* self, SfdFrmInfo** out, u32* outVal, SFMPVF_ReadCb cb) {
    SfdFrame* frm;
    SfdVfrm* vfrm;
    s32 v;

    if (SFSET_GetCond(self, 0xf) == 0 && self->pause == 1) {
        *out = NULL;
        return 0;
    }

    frm = SFMPVF_HoldFrm(self);
    if (frm == NULL) {
        *out = NULL;
        return 0;
    }

    vfrm = sfmpvf_SearchVfrm(self, frm);

    vfrm->state = 1;
    self->curFrame = frm;
    *out = &vfrm->info;
    cb(self, frm, *out);

    self->tim.curTime = (*out)->time;
    self->tim.curTimeUnit = (*out)->timeUnit;

    if (!SFTIM_IsGetFrmTime(self, *out)) {
        *out = NULL;
        return 0;
    }
    if (!SFTIM_ExecCyclicFrameOutput(self)) {
        *out = NULL;
        return 0;
    }

    if (self->field_0x0068 == 2) {
        v = self->displayCount;
        self->displayCount = v + 1;
        if (v + 1 < 0) {
            self->displayCount = 0;
        }
        frm->dispId = v;
        *outVal = v;
    }
    return 0;
}

static SfdFrame* sfmpvf_SearchFrmByDispId(SfdHandle* self, s32 dispId) {
    SfdFrame* p = self->frames;
    s32 i;

    for (i = 0; i < 16; i++, p++) {
        if (p->dispId == dispId) {
            return p;
        }
    }
    return NULL;
}

static SfdFrame* sfmpvf_SearchFrmByInfo(SfdHandle* self, SfdFrmInfo* info) {
    s32 i;
    SfdFrame* frames = self->frames;
    SfdVfrm* vfrm = self->vfrm;

    for (i = 0; i < 16; i++, vfrm++) {
        if (&vfrm->info == info) {
            return &frames[i];
        }
    }
    return NULL;
}

s32 SFMPVF_AddRead(SfdHandle* self, SfdFrmInfo* info, s32* rd) {
    void* cs;
    s32 err;
    s32 ret;
    SfdVfrm* rel;
    SfdFrame* frm;

    SFLIB_LockCs(&cs);
    do {
        if (self->field_0x0068 == 2) {
            frm = sfmpvf_SearchFrmByDispId(self, *rd);
            if (frm == NULL) {
                err = SFLIB_SetErr(self, 0xff000f1f);
                break;
            }
            rel = sfmpvf_SearchVfrmAdd(self, frm);
        } else {
            rel = (SfdVfrm*)((u8*)info - 8);
            if (rel->state != 1) {
                err = SFLIB_SetErr(self, 0xff000f0e);
                break;
            }
            frm = sfmpvf_SearchFrmByInfo(self, info);
            if (self->curFrame != frm) {
                err = SFLIB_SetErr(self, 0xff000f0f);
                break;
            }
        }
        err = 0;
    } while (0);
    if (err != 0) {
        ret = err;
    } else {
        rel->state = 0;
        if (frm != NULL) {
            if (frm->state == 4) {
                frm->state = 3;
            } else {
                frm->state = 0;
            }
            frm->dispId = -1;
        }
        ret = 0;
    }
    SFLIB_UnlockCs(&cs);
    return ret;
}

void SFMPVF_TermDec(SfdHandle* self) { self->termFlag = 1; }

u32 SFMPVF_IsTermDec(SfdHandle* self) { return self->termFlag; }

void SFMPVF_SetGopStat(SfdHandle* self) {
    SfdFrame* frm = self->frames;
    s32 cnt = self->frameCount;

    while (cnt-- > 0) {
        if (frm->state == 2 || frm->state == 4) {
            frm->field_0xFC = 1;
        }
        frm++;
    }
}

s32 SFMPVF_GetNumFrm(SfdHandle* self) {
    void* cs;
    s32 n;
    SfdFrame* frm;
    s32 cnt;

    SFLIB_LockCs(&cs);
    n = self->frameCount;
    frm = self->frames;
    cnt = 0;
    while (n-- > 0) {
        if ((frm->state == 2 || frm->state == 4) && frm->dispId == -1) {
            cnt++;
        }
        frm++;
    }
    if (self->termFlag == 1 && cnt == 0) {
        cnt = -1;
    }
    SFLIB_UnlockCs(&cs);
    return cnt;
}

SfdFrame* SFMPVF_AllocFrm(SfdHandle* self) {
    void* cs;
    SfdFrame* frm;
    s32 i;
    s32 n;

    SFLIB_LockCs(&cs);
    n = self->frameCount;
    frm = self->frames;
    for (i = 0; i < n; i++, frm++) {
        if (frm->state == 0 && frm->field_0x04 == 0) {
            frm->state = 1;
            break;
        }
    }
    if (i == n) {
        frm = NULL;
    }
    SFLIB_UnlockCs(&cs);
    return frm;
}

void SFMPVF_FreeFrm(SfdFrame* frm) {
    if (frm != NULL) {
        frm->state = 0;
    }
}

void SFMPVF_StbyFrm(SfdFrame* frm) {
    if (frm != NULL) {
        frm->state = 2;
    }
}

void SFMPVF_RefStbyFrm(SfdFrame* frm) {
    if (frm != NULL) {
        frm->state = 4;
    }
}

void SFMPVF_EndRefFrm(SfdFrame* frm) {
    if (frm == NULL) return;
    if (frm->state == 4) {
        frm->state = 2;
        return;
    }
    frm->state = 0;
}

s32 sfmpvf_IsChkFirst(SfdFrame* a, SfdFrame* b);

SfdFrame* SFMPVF_HoldFrm(SfdHandle* self) {
    void* cs;
    s32 i;
    s32 cnt;
    SfdFrame* frm;
    SfdFrame* best;
    s32 count;

    SFLIB_LockCs(&cs);
    count = self->frameCount;
    frm = self->frames;
    best = NULL;
    cnt = 0;
    for (i = 0; i < count; i++, frm++) {
        s32 st = frm->state;
        if ((st == 2 || st == 4) && frm->dispId == -1) {
            cnt++;
            if (sfmpvf_IsChkFirst(best, frm)) {
                best = frm;
            }
        }
    }
    if (cnt == 1 && self->termFlag == 0 && best->field_0xFC == 0) {
        best = NULL;
    }
    SFLIB_UnlockCs(&cs);
    return best;
}

void sfmpvf_SearchStbyFrm(SfdHandle* h, SfdFrame** outA, SfdFrame** outB);
u32 SFSET_GetCond(void* self, u32 idx);
s32 SFTIM_IsGetFrmTimeTunit(void* self, s32 cmpA, s32 cmpB);

s32 SFD_IsNextFrmReady(SfdHandle* h) {
    void* cs;
    SfdFrame* frm;
    SfdFrame* dummy;

    if (SFLIB_CheckHn(h) != 0) {
        SFLIB_SetErr(0, 0xff000183);
        return 0;
    }
    SFLIB_LockCs(&cs);
    if (h->errorState != 4) {
        frm = NULL;
    } else {
        sfmpvf_SearchStbyFrm(h, &dummy, &frm);
        if (frm != NULL && SFSET_GetCond(h, 0xf) != 0 &&
            SFTIM_IsGetFrmTimeTunit(h, frm->time, frm->timeUnit) == 0) {
            frm = NULL;
        }
    }
    SFLIB_UnlockCs(&cs);
    return frm != NULL;
}

void sfmpvf_SearchStbyFrm(SfdHandle* h, SfdFrame** outA, SfdFrame** outB) {
    SfdFrame* frm;
    s32 count;
    s32 cnt;
    s32 i;

    count = h->frameCount;
    *outA = NULL;
    *outB = NULL;
    frm = h->frames;
    cnt = 0;
    for (i = 0; i < count; i++, frm++) {
        s32 st = frm->state;
        if ((st == 2 || st == 4) && frm->dispId == -1) {
            cnt++;
            if (sfmpvf_IsChkFirst(*outA, frm)) {
                *outB = *outA;
                *outA = frm;
            } else if (sfmpvf_IsChkFirst(*outB, frm)) {
                *outB = frm;
            }
        }
    }
    if (h->termFlag == 0) {
        cnt--;
    }
    if (cnt <= 0) {
        *outA = NULL;
        *outB = NULL;
    } else if (cnt == 1) {
        *outB = NULL;
    }
}

s32 sfmpvf_IsChkFirst(SfdFrame* a, SfdFrame* b) {
    if (a == NULL) {
        return 1;
    }
    if (b->order < a->order) {
        return 1;
    }
    if (b->order > a->order) {
        return 0;
    }
    if (b->field_0xF0 < a->field_0xF0) {
        return 1;
    }
    if (b->field_0xF0 > a->field_0xF0) {
        return 0;
    }
    if (b->field_0xF4 < a->field_0xF4) {
        return 1;
    }
    if (b->field_0xF4 > a->field_0xF4) {
        return 0;
    }
    return b->field_0xF8 < a->field_0xF8;
}

s32 SFMPVF_ChkImageSize(SfdHandle* self, u32 w, u32 h) {
    if (self->picInf.width > 0 &&
        (self->picInf.width != (s32)w || self->picInf.height != (s32)h)) {
        return -1;
    }
    {
        s32 (*cb)(void*) = self->chkImageSize;
        void* arg = self->chkImageSizeArg;
        if (cb != NULL && cb(arg) != 0) {
            return -1;
        }
    }
    return 0;
}

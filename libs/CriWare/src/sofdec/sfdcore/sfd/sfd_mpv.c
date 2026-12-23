// Decompiled CriWare Sofdec sfd_mpv module.
#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/mpv/mpv_hdec.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_pts.h"

#define SFMPV_WORK_SIZE 0x12020 /* work of MPV_Init() for 8 handles */

u32 sfmpv_work[SFMPV_WORK_SIZE / 4] = {0};
u32 sfmpv_discard_wsiz = 0;

// ---------------------------------------------------------------------------
// External declarations
// ---------------------------------------------------------------------------

s32 MPV_SetCond(void* mpv, s32 cond, s32 val);
s32 MPV_GetCond(void* mpv, s32 cond, s32* out);
s32 MPV_SetErrFunc(void* mpv, void* cb, void* arg);
s32 MPV_Init(u32 a, void* b);
void MPV_Finish(void);
u32 MPV_Create(void);
s32 MPV_Destroy(void* mpv);
s32 MPV_GetLinkFlg(void* handle, u32* out_prev, u32* out_next);
s32 MPV_GetBitRate(void* handle, s32* out);
s32 MPV_GetVbvBufSiz(void* handle, s32* out_size, s32* out_avg, s32* out_max);
s32 MPV_CheckDelim(const u8* buf);
s32 MPV_IsEmptyBpic(const u8* data, s32 size, s32 numMb);
s32 MPV_IsEmptyPpic(const u8* data, s32 size, s32 numMb);
u8* MPV_SearchDelim(const u8* buf, s32 size, s32 mask);
u8* MPV_BsearchDelim(const u8* buf, s32 size, s32 mask);
s32 MPV_GetPicAtr(void* handle, void* out);
s32 MPV_SkipFrmSj(void* mpv, SJ sj);
s32 MPV_DecodeFrmSj(void* mpv, SJ sj, void* out);
void MPV_GetDctCnt(void* self, u32* out1, u32* out2);

s32 SFLIB_CheckHn(void* h);
s32 SFLIB_SetErr(void* h, u32 err_code);
s32 SFSET_GetCond(void* self, u32 idx);
void SFSET_SetCond(void* self, u32 idx, u32 val);
s32 SFHDS_GetColType(void* obj);
s32 SJRBF_GetFlowCnt(SJ sj, u32 a, u32 b);
s32 MPV_RequestStop(void* mpv);

s32 SFCON_IsEndcodeSkip(void* h);
s32 SFCON_IsVideoEndcodeSkip(void* h);
void SFCON_UpdateConcatTime(void* h, s32 delta);
s32 SFCON_ReadTotSmplQue(void* h, s32* lastSmpl, s32* value);
s32 SFSEEKI_IsSkip(SfdHandle* hn, u32* outSkipCount);
u32 SFTRN_IsSetup(void* self, u32 idx);
u32 SFPLY_GetResetFlg(void);
void SFPLY_AddSkipPic(void* self, u32 a, u32 b);
void SFPLY_AddDecPic(void* self, u32 a, u32 b);

void SFMPVF_InitPool(void);
s32 SFMPVF_ReadGlobalMpvPara(void* self);
s32 SFMPVF_WriteGlobalMpvPara(void* self);
void SFMPVF_ResetPicUsrBuf(void* self);
void SFMPVF_InitPicUsr(void* self);
void SFMPVF_SetGopStat(void* self);
void SFMPVF_TermDec(void* self);
u32 SFMPVF_IsTermDec(void* self);
s32 SFMPVF_GetNumFrm(void* self);
s32 SFMPVF_ChkImageSize(void* self, u32 w, u32 h);
void* SFMPVF_AllocFrm(void* self);
void SFMPVF_FreeFrm(void* frm);
void SFMPVF_RefStbyFrm(void* frm);
void SFMPVF_StbyFrm(void* frm);
void SFMPVF_EndRefFrm(void* frm);
void SFTIM_InitTtu(SfdTimTtu* ttu, s32 time);
void SFTIM_Tc2Time(SfdTc* tc, s32* time, s32* unit);
void SFTIM_UpdateItime(SfdTim* tim, s32 itime);
s32 SFTIM_GetNextItime(SfdTim* tim, s32 itime);
void SFTIM_GetSpeed(SfdHandle* h, s32* num, s32* den);
s32 SFTIM_GetTime(SfdHandle* h, s32* time, s32* unit);
u64 SFTMR_GetTmr(void* self);
void SFTMR_AddTsum(SfdTsum* tsum, s64 delta);
int UTY_MulDiv(int a, int b, int c);
s64 UTY_MulDivRound64(s64 a, s64 b, s64 c);
s32 UTY_CmpTime(s32 a, s32 b, s32 c, s32 d);
int UTY_MemsetDword(u32* dst, u32 val, int count);
int MEM_Copy(void* dst, void* src, u32 size);
void* memcpy(void* dst, const void* src, u32 size);
int memcmp(const void* s1, const void* s2, u32 size);

// Internal functions
void sfmpv_ProcessAuxShc(SfdHandle* self);
s32 sfmpv_IsVbvEnough(SfdHandle* self);
u8* sfmpv_SearchDelim(SfdRingInf* inf, u32 mask, u32* out);
u8* sfmpv_BsearchDelim(SfdRingInf* inf, u32 mask, u32* out);
s32 sfmpv_NeedSafeDlmRefresh(SfdRingInf* inf, u32 dlm, u8* dlm_new);
s32 sfmpv_GetActiveSize(SfdHandle* self, s32* out1, s32* out2, s32* out3);
s32 sfmpv_DecodeOneUnit(SfdHandle* self, s32 siz, s32 dlm, s32 nextDlm, s32* out);
s32 sfmpv_ConcatSub(SfdHandle* self);
s32 sfmpv_DecodePicAtr(SfdHandle* self, SJCK* ck, SJ sj, s32 pat, s32* out);
s64 sfmpv_ComplementPts(SfdTim* tim, SfdPtsRun* run, SfdMpvPicAtr* atr, SfdPtsEntry* ent, s32 newGop, s64* picPts, s32 rate);
void sfmpv_CalcRepeatField(SfdHandle* self, SfdMpvPicAtr* atr, s32 newGop);
void sfmpv_DoReformTc(SfdHandle* self, SfdMpvPicAtr* atr, s64 pts, s32 newGop);
void sfmpv_Pts2Tc(s64 pts, s32 rate, s32 drop, s32 tempRef, SfdTc* tc);
void sfmpv_NextTc(SfdTc* prev, SfdTc* next);
s32 sfmpv_FirstPicAtr(SfdHandle* self, void* mpv, SfdMpvPicAtr* atr, SJCK* ck);
void sfmpv_SetMpvHd(SfdHandle* self, s32 bitrate, SJCK* ck);
s32 sfmpv_ChkBufSiz(SfdHandle* self, SfdPicInf* inf);
s32 sfmpv_IsSkip(SfdHandle* self, SJCK* ck);
s32 sfmpv_IsEmptyBpic(SfdHandle* self, s32 type, SJCK* ck);
void sfmpv_UpdateDefect(SfdHandle* self, SfdMpvPicAtr* frm, s32 mode);
s32 sfmpv_IsLate(SfdHandle* self, s32 type);
s32 sfmpv_SkipFrm(SfdHandle* self, SJ sj);
s32 sfmpv_DecodeFrm(SfdHandle* self, SJ sj);
s32 sfmpv_SetFrmPara(SfdHandle* self, SfdMpvPicAtr* frm, SfdMpvFrmPara* para, SfdFrame** out);
void fn_803C9948(SfdHandle* a, SfdMpvSession* b, s32* out1, s32* out2);
void sfmpv_SetStartTtu(SfdHandle* self);
s32 sfmpv_GoDdelim(SfdHandle* self, SJ sj, u32 mask);
s32 sfmpv_InitInf(SfdHandle* self, SfdMpvSession* shc);
void sfmpv_InitFrmObj(SfdFrame* frm, u8* const* adr, s32 count);
s32 sfmpv_ReprocessShc(SfdHandle* self, SfdMpvSession* shc, s32* out);
void sfmpv_SetFrmInf(SfdHandle* self, SfdFrame* frm, SfdFrmInfo* info);
s32 SFMPV_Seek(SfdHandle* self);

void sfmpv_ErrFn(s32 val, u32 err);
s32 fn_803C34F8(s32 val, u32 err_code);

// Global data
extern SfdTraceCtx* gpSfdCoreTraceCb;
extern const SfdTrIf SFD_tr_ad_adxt;
int SFMPV_RequestStop(SfdHandle* self); int SFMPV_Start(void); int SFMPV_Stop(void); int SFMPV_Pause(void);
s32 SFMPV_GetWrite(void* h); s32 SFMPV_AddWrite(void* h); void SFMPV_GetRead(void* self, void* a, void* b);
void SFMPV_AddRead(void); int fn_803CA368(void); int SFMPV_Finish(void); s32 SFMPV_Init(void);
s32 SFMPV_ExecServer(SfdHandle* self); s32 SFMPV_Create(SfdHandle* self); s32 SFMPV_Destroy(SfdHandle* self);
/* JP map: SFD_tr_vd_mpv (MPEG video decode transfer module interface) */
const SfdTrIf SFD_tr_vd_mpv = {
    SFMPV_Init, SFMPV_Finish, SFMPV_ExecServer, SFMPV_Create,
    SFMPV_Destroy, SFMPV_RequestStop, SFMPV_Start, SFMPV_Stop,
    SFMPV_Pause, SFMPV_GetWrite, SFMPV_AddWrite, SFMPV_GetRead,
    SFMPV_AddRead, SFMPV_Seek, fn_803CA368,
};
const s32 sfmpv_fps_round[9] = {0, 24, 24, 25, 30, 30, 50, 60, 60};
/* Pictures per period of the drop-frame time code */
typedef struct SfdDropTbl {
    s32 hour;              /* 0x00 */
    s32 min10;             /* 0x04 ten minutes */
    s32 min1st;            /* 0x08 first minute of the ten, drops nothing */
    s32 min;               /* 0x0c the other nine */
    s32 sec1st;            /* 0x10 first second of a dropping minute */
    s32 sec;               /* 0x14 */
    s32 minPer10;          /* 0x18 */
    s32 drop;              /* 0x1c picture numbers skipped */
} SfdDropTbl;              /* 0x20 */

const SfdDropTbl sfmpv_conv_29_97 = {107892, 17982, 1800, 1798, 28, 30, 10, 2};
const SfdDropTbl sfmpv_conv_59_94 = {215784, 35964, 3600, 3596, 56, 60, 10, 4};
extern const s32 SFTIM_prate[];
extern SfdTrcRec sTraceSfmpvExecServer;
extern SfdTrcRec sTraceDecodePicAtr;
extern SfdTrcRec sTraceDecodeFrm;
extern SfdTrcRecIn sTraceDecodePicAtrRet;
extern SfdTrcRecIn sTraceSfdIsSkip;
extern SfdTrcRecIn sTraceSfdWaitSupply;
extern SfdTrcRecIn sTraceSfdWaitRelFrm;
extern SfdTrcRecIn sTraceSfmpvConcatSub;

// ---------------------------------------------------------------------------
// SFD_SetMpvCond
// ---------------------------------------------------------------------------
s32 SFD_SetMpvCond(SfdHandle* h, s32 cond, s32 val) {
    void* mpv;
    if (h == NULL) {
        mpv = NULL;
    } else {
        if (SFLIB_CheckHn(h) != 0) {
            return SFLIB_SetErr(0, 0xff000181);
        }
        mpv = *(void**)h->trn[2].hdr;
    }
    if (cond == 5) {
        val = 0;
    }
    if (MPV_SetCond(mpv, cond, val) != 0) {
        return SFLIB_SetErr(h, 0xff000f12);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// SFMPV_SaveCond
// ---------------------------------------------------------------------------
s32 SFMPV_SaveCond(SfdHandle* h, s32* conds, u32 count) {
    void* mpv;
    s32 i;
    s32 max;
    u32 n;
    mpv = *(void**)h->trn[2].hdr;
    if (mpv == NULL) {
        return 0;
    }
    n = count >> 2;
    max = 0x10;
    if (n <= 0x10) {
        max = n;
    }
    for (i = 0; i < max; i++) {
        MPV_GetCond(mpv, i, conds + i);
    }
    return max;
}

// ---------------------------------------------------------------------------
// SFMPV_RestoreCond
// ---------------------------------------------------------------------------
void SFMPV_RestoreCond(SfdHandle* h, s32* conds, s32 count) {
    void* mpv = *(void**)h->trn[2].hdr;
    if (mpv != NULL) {
        s32 i;
        for (i = 0; i < count; i++) {
            MPV_SetCond(mpv, i, conds[i]);
        }
    }
}

// ---------------------------------------------------------------------------
// SFD_SetMbCb
// ---------------------------------------------------------------------------
void MPV_SetMbCb(void* p, u32 a, u32 b, u32 c);
void SFD_SetMbCb(SfdHandle* self, u32 a, u32 b, u32 c) {
    void* arg1 = *(void**)self->trn[2].hdr;
    ((u32*)self)[0xd8c / 4] = a;
    ((u32*)self)[0xd88 / 4] = c;
    ((u32*)self)[0xd84 / 4] = b;
    MPV_SetMbCb(arg1, a, b, c);
}

// ---------------------------------------------------------------------------
// SFMPV_Init
// ---------------------------------------------------------------------------
s32 SFMPV_Init(void) {
    s32 r;
    if (MPV_SetErrFunc(0, sfmpv_ErrFn, 0) != 0) {
        return SFLIB_SetErr(0, 0xff000f0b);
    }
    r = MPV_Init(8, sfmpv_work);
    if (r != 0) {
        return fn_803C34F8(0, ((u32)r + 0xfd0000 == 0xff05) ? 0xff000f13 : 0xff000f01);
    }
    SFMPVF_InitPool();
    sfmpv_discard_wsiz = 0;
    return 0;
}

// ---------------------------------------------------------------------------
// SFMPV_Finish
// ---------------------------------------------------------------------------
int SFMPV_Finish(void) {
    MPV_Finish();
    return 0;
}

static s32 sfmpv_IsEndDec(SfdHandle* sfd, s32 numFrm) {
    if (SFMPVF_IsTermDec(sfd) != 0) {
        if (numFrm == 0) {
            return 1;
        }
        if (sfd->field_0x0068 == 1 && numFrm == 1 &&
            sfd->plyInf.getFrm > sfd->plyInf.relFrm) {
            return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// SFMPV_ExecServer
// ---------------------------------------------------------------------------
s32 SFMPV_ExecServer(SfdHandle* self) {
    s32 ret;
    s32 idx;
    s32 ch;
    s32 v1;
    s32 out;
    s32 v2;
    s32 v3;
    u32 writeCnt;
    u32 readCnt;
    SJ sj;

    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfmpvExecServer.entry.args[0].value = self;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfmpvExecServer.entry);
    }

    do {
    if (SFSET_GetCond(self, 5) == 0) {
        ret = 0;
        break;
    }
    if (SFBUF_GetTermFlg(self, self->trn[2].termIdx) == 1) {
        ret = 0;
        break;
    }
    if (SFSET_GetCond(self, 0x1c) != 0 && SFHDS_GetColType(self) != -1) {
        SFD_SetMpvCond(self, 5, 0);
    }
    if (self->errorState == 2) {
        sfmpv_ProcessAuxShc(self);
    }
    ret = 0;
    for (;;) {
        if (self->field_0x0070 != 0) break;
        if (self->field_0x0074 != 0) break;
        ret = sfmpv_GetActiveSize(self, &v1, &v2, &v3);
        if (ret != 0) break;
        ret = sfmpv_DecodeOneUnit(self, v1, v2, v3, &out);
        if (ret != 0) break;
        if (out == 0) break;
    }
    {
        SFBUF_RingGetSj(self, self->trn[2].bufIdx, &sj);
        SFBUF_GetFlowCnt(sj, &readCnt, &writeCnt);
        self->plyInf.mpvSupplied = SFBUF_UpdateFlowCnt((u32)(self->plyInf.mpvSupplied >> 32), (u32)self->plyInf.mpvSupplied, readCnt);
        ch = self->trn[2].termIdx;
        idx = self->trn[2].bufIdx;
        if (SFBUF_GetPrepFlg(self, ch) != 1 && SFBUF_GetPrepFlg(self, idx) == 1) {
            s32 r;
            if (SFMPVF_IsTermDec(self) != 0) {
                r = 1;
            } else {
                s32 n = self->field_0x0030;
                idx = self->cond[0x17];
                if (idx == -1) {
                    idx = n + 2;
                }
                if (n + 2 < idx) {
                    idx = n + 2;
                }
                s32 numFrm = SFMPVF_GetNumFrm(self);
                if (self->field_0x0068 == 2) {
                    numFrm += self->plyInf.getFrm;
                }
                if (numFrm >= idx && sfmpv_IsVbvEnough(self) != 0) {
                    r = 1;
                } else {
                    r = 0;
                }
            }
            if (r != 0) {
                SFBUF_SetPrepFlg(self, ch, 1);
                if (self->tim.ttuE.time != 0x7fff0000 + 0xffff) {
                    self->tim.ttuE.flag = 1;
                }
            }
        }
    }
    idx = SFMPVF_GetNumFrm(self);
    if (idx != -1) {
        if (sfmpv_IsEndDec(self, idx) == 0)
            break;
    }
    SFBUF_SetTermFlg(self, self->trn[2].termIdx, 1);
    if (self->plyInf.decPic == 0) {
        SFSET_SetCond(self, 5, 0);
    }
    } while (0);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfmpvExecServer.exit.args[0].value = &self->plyInf.mpvSupplied;
        sTraceSfmpvExecServer.exit.args[1].value = &self->plyInf.mpvConsumed;
        sTraceSfmpvExecServer.exit.args[2].value = &self->plyInf.mpvDiscarded;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfmpvExecServer.exit);
    }
    return ret;
}

// ---------------------------------------------------------------------------
// sfmpv_ProcessAuxShc
// ---------------------------------------------------------------------------
void sfmpv_ProcessAuxShc(SfdHandle* self) {
    SfdMpvSession* e = self->trn[2].hdr;
    void* p = e->mpv;
    SJCK ck;
    s32 nbyte;
    ck.data = (u8*)self->field_0x0d90;
    ck.len = (s32)self->field_0x0d94;
    if (ck.data == NULL || ck.len == 0)
        return;
    if (e->pattern != 0xc0)
        return;
    if (MPV_DecodePicAtr(p, &ck, &nbyte) == 0) {
        e->state = 2;
        e->pattern = 0xc8;
    }
}

// ---------------------------------------------------------------------------
// sfmpv_IsVbvEnough
// ---------------------------------------------------------------------------
s32 sfmpv_IsVbvEnough(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    s32 bitrate;
    s32 v;
    s32 i;
    if (SFBUF_GetTermFlg(self, self->trn[2].bufIdx) == 1) {
        return 1;
    }
    if (self->fhd.info.active != 0 && self->fhd.info.video[8] == 0) {
        return 1;
    }
    MPV_GetBitRate(mpv, &bitrate);
    if (bitrate == 0x3ffff) {
        return 1;
    }
    if (SFBUF_GetWTot(self, 1) >= shc->vbvLimit) {
        return 1;
    }
    i = SFTRN_IsSetup(self, 1) ? 0 : 1;
    v = SFBUF_GetRingBufSiz(self, i);
    if (SFBUF_GetWTot(self, i) >= v) {
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_GetActiveSize
// ---------------------------------------------------------------------------
s32 sfmpv_GetActiveSize(SfdHandle* self, s32* out1, s32* out2, s32* out3) {
    SfdRingInf inf;
    u8* dlm;      /* sp+0x14 */
    u8* dlm_size; /* sp+0x10 */
    u32 type;     /* sp+0x0c: delimiter type */
    u32 chk;      /* sp+0x08: BsearchDelim out / MPV_CheckDelim result */
    u8* r;
    s32 ret;
    s32 tmp = 0;
    s32 ch;

    ch = self->trn[2].bufIdx;
    *out1 = 0;
    *out2 = 0;
    *out3 = 0;
    ret = SFBUF_RingGetRead(self, ch, &inf);
    if (ret != 0) {
        return ret;
    }
    if (inf.ck[0].len == 0) {
        return 0;
    }
    r = sfmpv_SearchDelim(&inf, 0xce, &type);
    if (r != inf.ck[0].data) {
        if (r != 0) {
            u32 v;
            if (inf.ck[0].data <= r && r < inf.ck[0].data + inf.ck[0].len) {
                v = r - inf.ck[0].data;
            } else if (inf.ck[1].data <= r && r < inf.ck[1].data + inf.ck[1].len) {
                v = inf.ck[0].len + (r - inf.ck[1].data);
            } else {
                v = 0;
            }
            *out1 = v;
        } else {
            s32 n = inf.ck[0].len + inf.ck[1].len - 3;
            *out1 = n < 0 ? 0 : n;
        }
        if (*out1 > 0) {
            *out3 = 1;
        }
        return 0;
    }
    *out2 = type;
    *out1 = 4;
        if ((type & 0x80) != 0) {
            return 0;
        }
        SFBUF_RingGetDlm(self, ch, &dlm, &dlm_size);
        if (sfmpv_NeedSafeDlmRefresh(&inf, type, dlm) != 0) {
            u8* end;
            dlm = NULL;
            if (inf.ck[1].len == 0) {
                end = inf.ck[0].data + inf.ck[0].len;
            } else {
                end = inf.ck[1].data + inf.ck[1].len;
            }
            if (dlm_size != end) {
                dlm_size = end;
                dlm = sfmpv_BsearchDelim(&inf, 0xcc, &chk);
                SFBUF_RingSetDlm(self, ch, dlm, dlm_size);
            }
        }
        if (dlm == 0) {
            tmp = self->trn[2].bufIdx;
            s32 siz = SFBUF_GetRingBufSiz(self, tmp);
            s32 n = siz - SFBUF_RingGetDataSiz(self, tmp);
            if (n < self->field_0x002c) {
                return SFLIB_SetErr(self, 0xff000f1c);
            }
            return 0;
        }
        chk = MPV_CheckDelim(dlm);
        switch ((s32)chk) {
        case 8:
            if ((type & 0x40) != 0) {
                u8* dr = sfmpv_SearchDelim(&inf, 8, &type);
                if (dr == 0 || dr == dlm) {
                    tmp = self->trn[2].bufIdx;
                    s32 n = SFBUF_GetRingBufSiz(self, tmp) - SFBUF_RingGetDataSiz(self, tmp);
                    if (n < self->field_0x002c) {
                        return SFLIB_SetErr(self, 0xff000f1c);
                    }
                    return 0;
                }
            }
            break;
        case 4:
            if ((type & 0x48) != 0) {
                u8* dr = sfmpv_SearchDelim(&inf, 4, &type);
                if (dr == 0 || dr == dlm) {
                    tmp = self->trn[2].bufIdx;
                    s32 n = SFBUF_GetRingBufSiz(self, tmp) - SFBUF_RingGetDataSiz(self, tmp);
                    if (n < self->field_0x002c) {
                        return SFLIB_SetErr(self, 0xff000f1c);
                    }
                    return 0;
                }
            }
        }
        {
            u32 val;
            if (inf.ck[0].data <= dlm && dlm < inf.ck[0].data + inf.ck[0].len) {
                val = dlm - inf.ck[0].data;
            } else if (inf.ck[1].data <= dlm && dlm < inf.ck[1].data + inf.ck[1].len) {
                val = inf.ck[0].len + (dlm - inf.ck[1].data);
            } else {
                val = 0;
            }
            *out1 = val;
        }
        return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_NeedSafeDlmRefresh
// ---------------------------------------------------------------------------
s32 sfmpv_NeedSafeDlmRefresh(SfdRingInf* inf, u32 dlm, u8* dlm_new) {
    u8 tmp[4];
    u8* r;
    if (dlm_new == 0) {
        return 1;
    }
    if (dlm_new == inf->ck[0].data) {
        return 1;
    }
    if (dlm_new > inf->ck[0].data && (s32)(dlm_new - inf->ck[0].data) <= 3) {
        return 1;
    }
    if (dlm_new >= inf->ck[0].data && dlm_new < inf->ck[0].data + inf->ck[0].len) {
        /* first-half window: delimiter tail may wrap across the ring segments */
        s32 n = dlm_new + 4 - (inf->ck[0].data + inf->ck[0].len);
        if (n > 0) {
            if (n > inf->ck[1].len) {
                return 1;
            }
            memcpy(tmp, dlm_new, 4 - n);
            memcpy(tmp + 4 - n, inf->ck[1].data, n);
        } else {
            memcpy(tmp, dlm_new, 4);
        }
    } else {
        /* second-half window */
        if (dlm_new >= inf->ck[1].data && dlm_new < inf->ck[1].data + inf->ck[1].len) {
            s32 n = dlm_new + 4 - (inf->ck[1].data + inf->ck[1].len);
            if (n > 0) {
                return 1;
            }
            memcpy(tmp, dlm_new, 4);
        } else {
            return 1;
        }
    }
    {
        s32 v = MPV_CheckDelim(tmp);
        if (v == 0x40 || v == 0x80) {
            /* no refresh needed */
        } else {
            switch (v) {
            case 8:
                if ((dlm & 0x40) != 0) {
                    r = sfmpv_SearchDelim(inf, 8, &dlm);
                    if (r == 0 || r == dlm_new) {
                        return 1;
                    }
                }
                break;
            case 4:
                if ((dlm & 0x48) != 0) {
                    r = sfmpv_SearchDelim(inf, 4, &dlm);
                    if (r == 0 || r == dlm_new) {
                        return 1;
                    }
                }
                break;
            default:
                return 1;
            }
        }
        return 0;
    }
}

// ---------------------------------------------------------------------------
// sfmpv_SearchDelim
// ---------------------------------------------------------------------------
u8* sfmpv_SearchDelim(SfdRingInf* inf, u32 mask, u32* out) {
    u8* p;
    s32 bound;
    u8* r2;
    s32 i;
    s32 n1;
    s32 n2;
    u8* r;
    u8 tmp[8];
    *out = 0;
    r = MPV_SearchDelim(inf->ck[0].data, inf->ck[0].len, mask);
    if (r != 0) {
        *out = MPV_CheckDelim(r);
        return r;
    }
    if (inf->ck[1].len == 0) {
        return 0;
    }
    n1 = inf->ck[0].len;
    n1 = (n1 < 3) ? n1 : 3;
    n2 = inf->ck[1].len;
    n2 = (n2 < 3) ? n2 : 3;
    memcpy(tmp, inf->ck[0].data + inf->ck[0].len - n1, n1);
    memcpy(tmp + n1, inf->ck[1].data, n2);
    bound = n1 + n2 - 3;
    p = tmp;
    for (i = 0; i < bound; i++) {
        u32 v = MPV_CheckDelim(p);
        if ((v & mask) != 0) {
            *out = v;
            {
                u8* off = inf->ck[0].data + inf->ck[0].len - n1;
                return off + i;
            }
        }
        p++;
    }
    r2 = MPV_SearchDelim(inf->ck[1].data, inf->ck[1].len, mask);
    if (r2 != 0) {
        *out = MPV_CheckDelim(r2);
        return r2;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_BsearchDelim
// ---------------------------------------------------------------------------
u8* sfmpv_BsearchDelim(SfdRingInf* inf, u32 mask, u32* out) {
    u8* p;
    s32 bound;
    u8* r2;
    s32 i;
    s32 n1;
    s32 n2;
    u8* r;
    u8 tmp[8];
    *out = 0;
    if (inf->ck[1].len != 0) {
        r = MPV_BsearchDelim(inf->ck[1].data + inf->ck[1].len, inf->ck[1].len, mask);
        if (r != 0) {
            *out = MPV_CheckDelim(r);
            return r;
        }
        n1 = inf->ck[0].len;
        n1 = (n1 < 3) ? n1 : 3;
        n2 = inf->ck[1].len;
        n2 = (n2 < 3) ? n2 : 3;
        memcpy(tmp, inf->ck[0].data + inf->ck[0].len - n1, n1);
        memcpy(tmp + n1, inf->ck[1].data, n2);
        bound = n1 + n2 - 3;
        p = tmp;
        for (i = 0; i < bound; i++) {
            u32 v = MPV_CheckDelim(p);
            if ((v & mask) != 0) {
                *out = v;
                {
                    u8* off = inf->ck[0].data + inf->ck[0].len - n1;
                    return off + i;
                }
            }
            p++;
        }
    }
    r2 = MPV_BsearchDelim(inf->ck[0].data + inf->ck[0].len, inf->ck[0].len, mask);
    if (r2 != 0) {
        *out = MPV_CheckDelim(r2);
        return r2;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_DecodeOneUnit
// ---------------------------------------------------------------------------
static void sfmpv_AddRtot(SfdHandle* self, s32 len) {
    SFBUF_AddRtotSj(self, self->trn[2].bufIdx, len);
    self->plyInf.mpvConsumed += len;
    if (len > 0) {
        self->execFlg = 1;
    }
}

/* Drops the sequence end codes in front of the next unit. */
static void sfmpv_SkipEndcode(SfdHandle* self, SJ sj) {
    SJCK ck;

    for (;;) {
        sj->vtbl->GetChunk(sj, SJ_DATA, 4, &ck);
        if (ck.len != 4 || MPV_CheckDelim(ck.data) != 0x80) {
            break;
        }
        sj->vtbl->PutChunk(sj, SJ_FREE, &ck);
        sfmpv_AddRtot(self, 4);
    }
    sj->vtbl->UngetChunk(sj, SJ_DATA, &ck);
}

/* Continues with the next stream of a concatenated playback. */
static s32 sfmpv_Concat(SfdHandle* self, SJ sj) {
    if (sfmpv_ConcatSub(self) == -1) {
        return -1;
    }
    sfmpv_SkipEndcode(self, sj);
    return 0;
}

/* Same for a stream where only the video is concatenated. */
static void sfmpv_ConcatVideo(SfdHandle* self, SJ sj) {
    sfmpv_SkipEndcode(self, sj);
}

/* End code reached: remember where the video ends */
static void sfmpv_SetEndTtu(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &tim->ttuB;
    s32 bufIdx = self->trn[2].bufIdx;

    if (self->trn[2].field_0x20 < 0) {
        self->trn[2].field_0x20 = SFBUF_GetRTot(self, bufIdx) + 4;
    }
    if (ttu->time < 0) {
        *ttu = tim->ttuA;
    }
}

/* One of the playback limits (picture count, PTS) is reached */
static s32 sfmpv_IsLimit(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 maxPic = SFSET_GetCond(self, 0x4c);
    s32 maxPts = SFSET_GetCond(self, 0x4d);

    if (maxPic != -1 && self->plyInf.decPic >= maxPic) {
        return 1;
    }
    if (maxPts != -1 && shc->pts > maxPts) {
        return 1;
    }
    return 0;
}

static s32 sfmpv_IsTerm(SfdHandle* self, s32 siz, s32 dlm) {
    if (dlm == 0x80) {
        return 1;
    }
    if (siz <= 4 && SFBUF_GetTermFlg(self, self->trn[2].bufIdx) == 1) {
        return 1;
    }
    return sfmpv_IsLimit(self) != 0;
}

/* First contiguous piece of the unread video data */
static void sfmpv_GetReadChunk(SfdHandle* self, SJCK* ck) {
    SfdRingInf inf;

    if (SFBUF_RingGetRead(self, self->trn[2].bufIdx, &inf) != 0) {
        ck->data = NULL;
        ck->len = 0;
    } else {
        *ck = inf.ck[0];
    }
}

s32 sfmpv_DecodeOneUnit(SfdHandle* self, s32 siz, s32 dlm, s32 nextDlm, s32* out) {
    s32 ret;
    SfdMpvSession* shc;
    s32 bufIdx;
    SJCK ck;
    SJ sj;
    s32 stat;

    *out = 0;
    self->plyInf.field_0x28 = 0;
    shc = self->trn[2].hdr;
    bufIdx = self->trn[2].bufIdx;
    if (shc->pattern != 0xcc || shc->field_0x0f8 == 0) {
        dlm &= 0xcc;
    }
    ret = SFBUF_RingGetSj(self, bufIdx, &sj);
    if (ret != 0) {
        return 0;
    }
    if ((dlm & 0xc8) != 0) {
        SFMPVF_SetGopStat(self);
    }
    if (dlm == 0x80) {
        sfmpv_SetEndTtu(self);
    }
    if (dlm == 0x80 && SFCON_IsEndcodeSkip(self) != 0) {
        if (sfmpv_Concat(self, sj) == 0) {
            *out = 1;
        }
    } else if (dlm == 0x80 && SFCON_IsVideoEndcodeSkip(self) != 0) {
        sfmpv_ConcatVideo(self, sj);
        *out = 1;
    } else if (nextDlm == 0 && sfmpv_IsTerm(self, siz, dlm) != 0) {
        SFMPVF_TermDec(self);
    } else if (nextDlm == 0 && siz <= 4) {
        self->plyInf.field_0x28 = 1;
        if (gpSfdCoreTraceCb != NULL) {
            sTraceSfdWaitSupply.entry.args[0].value = self;
            gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdWaitSupply.entry);
        }
    } else if ((dlm & 0x4c) != 0) {
        sfmpv_GetReadChunk(self, &ck);
        ret = sfmpv_DecodePicAtr(self, &ck, sj, dlm, &stat);
        if (ret != 0) {
            return ret;
        }
        if (stat == 0) {
            if ((dlm & shc->pattern) != 0) {
                shc->pattern = 0xcc;
            }
            shc->field_0x0f8 = 1;
        }
        if (dlm == 0x40 && stat == -2) {
            shc->pattern = 0xc0;
        }
        *out = 1;
    } else if ((dlm & 2) != 0) {
        sfmpv_GetReadChunk(self, &ck);
        if (sfmpv_IsSkip(self, &ck) != 0) {
            ret = sfmpv_SkipFrm(self, sj);
            if (ret == 0) {
                *out = 1;
            }
        } else {
            ret = sfmpv_DecodeFrm(self, sj);
        }
    } else if (dlm != 0x80) {
        if (sfmpv_GoDdelim(self, sj, 0xcc) > 0) {
            *out = 1;
        }
    }
    return ret;
}

// ---------------------------------------------------------------------------
// sfmpv_ConcatSub
// ---------------------------------------------------------------------------
static s32 sfmpv_CalcConcatTimeTc(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* base = &tim->ttuBase;
    SfdTimTtu* ttu = &tim->ttuA;
    SfdTc tc;
    s32 time;
    s32 unit;

    if (ttu->flag == 0) {
        return 0;
    }
    sfmpv_NextTc(&ttu->tc, &tc);
    tc.tempRef = 0;
    SFTIM_Tc2Time(&tc, &time, &unit);
    return time - base->time;
}

static s32 sfmpv_CalcConcatTimeSmpl(SfdHandle* self) {
    s32 smpl;
    s32 sfreq;
    s32 time;

    if (self->trTbl[3] != &SFD_tr_ad_adxt) {
        smpl = 0;
        sfreq = 44100;
    } else if (SFCON_ReadTotSmplQue(self, &smpl, &sfreq) == 0) {
        return -1;
    }
    self->tim.concat.field_0x90 += smpl;
    time = UTY_MulDiv(self->tim.concat.field_0x90, self->tim.ttuBase.unit, sfreq) - self->tim.concat.time;
    if (time < 0) {
        time = 0;
    }
    return time;
}

s32 sfmpv_ConcatSub(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 time;

    if (SFSET_GetCond(self, 6) == 0) {
        time = sfmpv_CalcConcatTimeTc(self);
    } else {
        time = sfmpv_CalcConcatTimeSmpl(self);
        if (time < 0) {
            return -1;
        }
    }
    if (time > 0) {
        SFCON_UpdateConcatTime(self, time);
        shc->frmSeq++;
        if (gpSfdCoreTraceCb != NULL) {
            sTraceSfmpvConcatSub.entry.args[0].value = self;
            sTraceSfmpvConcatSub.entry.args[1].value = &shc->frmSeq;
            sTraceSfmpvConcatSub.entry.args[2].value = &time;
            sTraceSfmpvConcatSub.entry.args[3].value = &self->tim.concat.time;
            sTraceSfmpvConcatSub.entry.args[4].value = &self->tim.field_0x160;
            gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfmpvConcatSub.entry);
        }
    }
    SFTIM_InitTtu(&self->tim.ttuBase, 0x7fffffff);
    SFTIM_InitTtu(&self->tim.ttuA, -1);
    shc->pattern = 0xc0;
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_DecodePicAtr
// ---------------------------------------------------------------------------
/* A decoder call that ran out of data is no error as long as it consumed
 * something. */
static s32 sfmpv_ChkMpvErr(SfdHandle* self, s32 ret, s32 len, s32 err) {
    switch (ret) {
    case 0:
        return 0;
    case -2:
        if (len > 0) {
            return 0;
        }
        return SFLIB_SetErr(self, -2);
    case -3:
        if (len > 0) {
            return 0;
        }
        return SFLIB_SetErr(self, -3);
    default:
        return SFLIB_SetErr(self, err);
    }
}

static void sfmpv_ReadPts(SfdHandle* self, SfdMpvPicAtr* atr, u8* delim, s32 newGop, s64* pts, s64* picPts) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 bufIdx = self->trn[2].bufIdx;
    SfdPtsEntry ent;
    s32 rate;

    *pts = -1;
    *picPts = -1;
    if (delim != 0) {
        SFPTS_ReadPtsQue(self, bufIdx, delim, &ent);
        rate = SFTIM_prate[atr->rateIndex];
        if (self->fhd.info.active != 0 && self->fhd.info.video[4] != -1) {
            rate = self->fhd.info.video[4];
        }
        *pts = sfmpv_ComplementPts(&self->tim, &shc->ptsRun, atr, &ent, newGop, picPts, rate);
    }
}

/* The time code of the stream is unusable once it runs backwards or jumps. */
static s32 sfmpv_IsTcJump(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &tim->ttuA;
    SfdTc tc;
    s32 unit;
    s32 last;
    s32 time;
    s32 limit;

    if (ttu->flag == 0) {
        return 0;
    }
    tc = tim->tc;
    SFTIM_Tc2Time(&tc, &time, &unit);
    SFTIM_Tc2Time(&ttu->tc, &last, &unit);
    limit = unit * SFSET_GetCond(self, 0x35);
    if (time <= last) {
        return 1;
    }
    return time >= last + limit;
}

static void sfmpv_SetBaseTtu(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &tim->ttuBase;
    SfdTc tc;
    s32 time;
    s32 unit;

    if (ttu->flag == 0) {
        tc = tim->tc;
        tc.tempRef = 0;
        SFTIM_Tc2Time(&tc, &time, &unit);
        ttu->tc = tc;
        ttu->time = time;
        ttu->unit = unit;
        ttu->flag = 1;
    }
}

static void sfmpv_SetPicTtu(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* last = &tim->ttuA;
    SfdTimTtu* ttu = &tim->ttuC;
    SfdTc tc;
    s32 time;
    s32 unit;

    tc = tim->tc;
    SFTIM_Tc2Time(&tc, &time, &unit);
    ttu->tc = tc;
    ttu->time = time - tim->ttuBase.time;
    ttu->unit = unit;
    ttu->flag = 1;
    if (last->time <= ttu->time) {
        *last = *ttu;
    }
}

static void sfmpv_UpdateTtu(SfdHandle* self, SfdMpvPicAtr* atr, s64 pts, s32 newGop) {
    s32 mode = SFSET_GetCond(self, 0x34);

    if (mode == 0) {
        if (pts >= 0 || atr->field_0x30 == 0 || atr->field_0x57 != 0 || (newGop != 0 && sfmpv_IsTcJump(self) != 0)) {
            SFSET_SetCond(self, 0x34, 1);
            mode = 1;
        }
    }
    if (mode == 1) {
        sfmpv_DoReformTc(self, atr, pts, newGop);
    }
    sfmpv_SetBaseTtu(self);
    sfmpv_SetPicTtu(self);
}

s32 sfmpv_DecodePicAtr(SfdHandle* self, SJCK* ck, SJ sj, s32 pat, s32* out) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    SfdMpvPicAtr* atr = &shc->picAtr;
    s64 pts;
    s64 picPts;
    s32 ret;
    s32 len;
    s32 flow;
    u8* delim;

    self->picUsr.decSiz = 0;
    MPV_SetPicUsrBuf(mpv, self->picUsr.decBuf, self->picUsr.buf1Siz);
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceDecodePicAtr.entry.args[0].value = mpv;
        sTraceDecodePicAtr.entry.args[1].value = &flow;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceDecodePicAtr.entry);
    }
    *out = MPV_DecodePicAtrSj(mpv, sj);
    len = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    ret = sfmpv_ChkMpvErr(self, *out, len, 0xff000f04);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceDecodePicAtr.exit.args[0].value = &len;
        sTraceDecodePicAtr.exit.args[1].value = out;
        sTraceDecodePicAtr.exit.args[2].value = &ret;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceDecodePicAtr.exit);
    }
    sfmpv_AddRtot(self, len);
    if (ret != 0) {
        return ret;
    }
    if (*out == -2) {
        return 0;
    }
    *out = MPV_GetPicAtr(mpv, atr);
    if (*out != 0) {
        return SFLIB_SetErr(self, 0xff000f05);
    }
    if ((pat & 0x40) != 0) {
        if (SFMPVF_ChkImageSize(self, atr->width, atr->height) != 0) {
            *out = -2;
            return 0;
        }
    }
    if (atr->type == 1) {
        shc->field_0x0fc = 0;
    } else if (self->field_0x0040 == 3 && shc->refPrev != NULL) {
        s32 refTempRef = shc->refPrev->picAtr.tempRef;
        if (atr->type == 2) {
            if (atr->tempRef < refTempRef && refTempRef < 0x200) {
                shc->field_0x0fc = 1;
            }
        } else if (atr->type == 3) {
            if (atr->tempRef >= refTempRef) {
                shc->field_0x0fc = 1;
            }
        }
    }
    MPV_GetPicUsr(mpv, NULL, &self->picUsr.decSiz);
    if (shc->pts != atr->field_0x30) {
        shc->pts = atr->field_0x30;
        shc->repFld = 1;
    } else {
        shc->repFld = 0;
    }
    if ((pat & 0x40) != 0) {
        void (*cb)(void* arg, u8* adr, s32 size) = self->delimCb;
        void* arg = self->delimCbArg;
        if (cb != NULL) {
            u8* delim = MPV_SearchDelim(ck->data, ck->len, 1);
            if (delim != NULL) {
                cb(arg, ck->data, delim + 4 - ck->data);
            }
        }
    }
    delim = MPV_SearchDelim(ck->data, ck->len, 4);
    sfmpv_ReadPts(self, atr, delim, shc->repFld, &pts, &picPts);
    shc->picPts = picPts;
    if ((pat & shc->pattern) == 0) {
        return 0;
    }
    sfmpv_CalcRepeatField(self, atr, shc->repFld);
    sfmpv_UpdateTtu(self, atr, pts, shc->repFld);
    ret = sfmpv_FirstPicAtr(self, mpv, atr, ck);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceDecodePicAtrRet.entry.args[0].value = &atr->type;
        sTraceDecodePicAtrRet.entry.args[1].value = &atr->field_0x30;
        sTraceDecodePicAtrRet.entry.args[2].value = &atr->field_0x68;
        sTraceDecodePicAtrRet.entry.args[3].value = &self->tim.ttuC.time;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceDecodePicAtrRet.entry);
    }
    return ret;
}

// ---------------------------------------------------------------------------
// sfmpv_ComplementPts
// ---------------------------------------------------------------------------
#define SFMPV_MAX(a, b) (((a) > (b)) ? (a) : (b))

/* PTS (90 kHz) of num pictures; the rates are pictures per 1000 seconds */
#define SFMPV_PIC2PTS(num, rate) ((s64)(num) * (90000 * 1000) / (rate))

s64 sfmpv_ComplementPts(SfdTim* tim, SfdPtsRun* run, SfdMpvPicAtr* atr, SfdPtsEntry* ent, s32 newGop, s64* picPts, s32 rate) {
    s32 tempRef = atr->tempRef;
    s64 pts;
    s32 num;

    if (tim->firstPts < 0) {
        pts = ent->pts;
        if (pts < 0) {
            return -1;
        }
        pts = pts - SFMPV_PIC2PTS(tempRef, rate);
        tim->firstPts = SFMPV_MAX(pts, 0);
    }
    pts = ent->pts;
    if (pts >= 0 && memcmp(&run->last, ent, 4) != 0) {
        pts = pts - tim->firstPts;
        pts = SFMPV_MAX(pts, 0);
        run->last = *ent;
        run->count = 0;
        run->tempRef = tempRef;
        if (atr->type == 3) {
            run->maxRef = 1;
        } else {
            run->maxRef = 0;
        }
        *picPts = ent->pts;
    } else {
        pts = run->last.pts - tim->firstPts;
        pts = SFMPV_MAX(pts, 0);
        if (newGop != 0) {
            run->count += run->maxRef + 1;
            run->tempRef = 0;
            run->maxRef = 0;
        }
        num = tempRef - run->tempRef;
        run->maxRef = SFMPV_MAX(run->maxRef, num);
        pts += SFMPV_PIC2PTS(run->count + num, rate);
        pts = SFMPV_MAX(pts, 0);
    }
    return pts;
}

// ---------------------------------------------------------------------------
// sfmpv_CalcRepeatField
// ---------------------------------------------------------------------------
/* Playback time of a frame from the time code it was decoded with */
static void sfmpv_SetFrmTime(SfdTim* tim, SfdFrame* frm) {
    frm->timeUnit = frm->ttu.unit;
    frm->time = tim->concat.time + (frm->ttu.time - tim->ttuE.time);
    frm->field_0x58 = frm->ttu.time;
    frm->field_0x5c = frm->ttu.time + tim->concat.time;
    if (tim->maxTime < frm->time) {
        tim->maxTime = frm->time;
        tim->maxTimeUnit = frm->timeUnit;
    }
}

static void sfmpv_UpdateRefTtu(SfdHandle* self, SfdFrame* frm) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &frm->ttu;
    s32 time;
    s32 unit;

    SFTIM_Tc2Time(&ttu->tc, &time, &unit);
    ttu->time = time - tim->ttuBase.time;
    ttu->unit = unit;
    ttu->flag = 1;
    if (tim->ttuA.time <= ttu->time) {
        tim->ttuA = *ttu;
    }
}

void sfmpv_CalcRepeatField(SfdHandle* self, SfdMpvPicAtr* atr, s32 newGop) {
    SfdMpvSession* shc = self->trn[2].hdr;
    SfdRepFld* tbl = self->tim.repFld;
    s32 idx;
    s32 i;

    self->tim.tc.rate = atr->rateIndex;
    self->tim.tc.drop = atr->drop;
    self->tim.tc.hour = atr->hour;
    self->tim.tc.minute = atr->minute;
    self->tim.tc.second = atr->second;
    self->tim.tc.pict = atr->pict;
    self->tim.tc.tempRef = atr->tempRef;
    self->tim.tc.repNum = atr->field_0x54;
    self->tim.tc.repFld = 0;
    if (newGop != 0) {
        for (i = 0; i < 64; i++) {
            tbl[i].num = -1;
        }
        tbl[0].sum = -1;
    } else if (atr->type == 1 || atr->type == 2) {
        if (shc->refPrev != NULL) {
            s32 ref = shc->refPrev->picAtr.tempRef;
            s32 end = atr->tempRef;
            if (end < ref) {
                end += 0x400;
            }
            for (i = ref + 1; i < end; i++) {
                tbl[i % 64].num = -1;
            }
        }
    }
    idx = atr->tempRef % 64;
    tbl[idx].num = self->tim.tc.repNum;
    if (newGop != 0) {
        tbl[idx].sum = 0;
    } else if (atr->tempRef == 0 && tbl[0].sum == -1) {
        tbl[0].sum = 0;
    } else {
        for (i = 0; i < 64; i++) {
            SfdRepFld* prev = &tbl[(idx - i + 63) % 64];
            if (prev->num != -1) {
                tbl[idx].sum = prev->num + prev->sum;
                break;
            }
        }
    }
    self->tim.tc.repFld = tbl[idx].sum;
    if (atr->type == 3 && tbl[idx].num != 0 && shc->refPrev != NULL) {
        s32 ref = shc->refPrev->picAtr.tempRef % 64;
        tbl[ref].sum = tbl[idx].num + tbl[idx].sum;
        shc->refPrev->ttu.tc.repFld = tbl[ref].sum;
        sfmpv_UpdateRefTtu(self, shc->refPrev);
        sfmpv_SetFrmTime(&self->tim, shc->refPrev);
    }
}

// ---------------------------------------------------------------------------
// sfmpv_DoReformTc
// ---------------------------------------------------------------------------
void sfmpv_DoReformTc(SfdHandle* self, SfdMpvPicAtr* atr, s64 pts, s32 newGop) {
    SfdTim* tim = &self->tim;
    s32 rate = atr->rateIndex;
    s32 drop = atr->drop;
    s32 tempRef = atr->tempRef;

    if (pts >= 0) {
        sfmpv_Pts2Tc(pts, rate, drop, tempRef, &tim->tc);
    } else if (tim->ttuA.flag == 0) {
        if (self->see.avplay == NULL) {
            tim->tc.rate = rate;
            tim->tc.drop = 0;
            tim->tc.hour = 0;
            tim->tc.minute = 0;
            tim->tc.second = 0;
            tim->tc.pict = 0;
        } else {
            return;
        }
    } else if (newGop != 0) {
        sfmpv_NextTc(&tim->ttuA.tc, &tim->tc);
        tim->repFld[0].sum = tim->tc.repFld;
        tim->repFld[tempRef % 64].sum = tim->tc.repFld;
    } else {
        tim->tc.rate = tim->ttuA.tc.rate;
        tim->tc.drop = tim->ttuA.tc.drop;
        tim->tc.hour = tim->ttuA.tc.hour;
        tim->tc.minute = tim->ttuA.tc.minute;
        tim->tc.second = tim->ttuA.tc.second;
        tim->tc.pict = tim->ttuA.tc.pict;
    }
}

// ---------------------------------------------------------------------------
// sfmpv_Pts2Tc
// ---------------------------------------------------------------------------
void sfmpv_Pts2Tc(s64 pts, s32 rate, s32 drop, s32 tempRef, SfdTc* tc) {
    s32 prate = SFTIM_prate[rate];
    s32 round = sfmpv_fps_round[rate];
    s32 fld;
    s32 frm;
    s32 hour;
    s32 minute;
    s32 second;
    s32 pict;

    fld = UTY_MulDivRound64(pts, prate * 2, 90000 * 1000);
    tc->repFld = fld & 1;
    fld >>= 1;
    fld -= tempRef;
    frm = SFMPV_MAX(fld, 0);
    tc->rate = rate;
    tc->drop = drop;
    if (drop != 0 && (prate == 29970 || prate == 59940)) {
        const SfdDropTbl* tbl = (prate == 29970) ? &sfmpv_conv_29_97 : &sfmpv_conv_59_94;
        s32 min10;
        s32 rem;

        hour = frm / tbl->hour;
        rem = frm % tbl->hour;
        min10 = rem / tbl->min10;
        rem %= tbl->min10;
        if (rem < tbl->min1st) {
            minute = 0;
            second = rem / tbl->sec;
            pict = rem % tbl->sec;
        } else {
            rem -= tbl->min1st;
            minute = rem / tbl->min + 1;
            rem %= tbl->min;
            if (rem < tbl->sec1st) {
                second = 0;
                pict = rem + tbl->drop;
            } else {
                rem -= tbl->sec1st;
                second = rem / tbl->sec + 1;
                pict = rem % tbl->sec;
            }
        }
        minute += tbl->minPer10 * min10;
    } else {
        second = frm / round;
        pict = frm % round;
        minute = second / 60;
        second %= 60;
        hour = minute / 60;
        minute %= 60;
    }
    tc->hour = hour;
    tc->minute = minute;
    tc->second = second;
    tc->pict = pict;
}

// ---------------------------------------------------------------------------
// sfmpv_NextTc
// ---------------------------------------------------------------------------
void sfmpv_NextTc(SfdTc* prev, SfdTc* next) {
    s32 hour = prev->hour;
    s32 minute = prev->minute;
    s32 second = prev->second;
    s32 pict = prev->pict;
    s32 fld = prev->repNum + prev->repFld;
    s32 round = sfmpv_fps_round[prev->rate];

    pict += prev->tempRef;
    pict += 1;
    pict += fld / 2;
    fld %= 2;
    second += pict / round;
    pict %= round;
    minute += second / 60;
    second %= 60;
    hour += minute / 60;
    minute %= 60;
    /* pictures 0 and 1 of a minute do not exist, except every tenth minute */
    if (prev->drop != 0 && second == 0 && minute % 10 != 0 && (pict == 0 || pict == 1)) {
        pict = 2;
    }
    next->rate = prev->rate;
    next->drop = prev->drop;
    next->hour = hour;
    next->minute = minute;
    next->second = second;
    next->pict = pict;
    next->repFld = fld;
}

// ---------------------------------------------------------------------------
// sfmpv_FirstPicAtr
// ---------------------------------------------------------------------------
static void sfmpv_SetPicInf(SfdPicInf* inf, SfdMpvPicAtr* atr, s32 bitRate, s32 vbvSiz) {
    inf->width = atr->width;
    inf->height = atr->height;
    inf->field_0x08 = atr->mbWidth;
    inf->field_0x0c = atr->mbHeight;
    inf->rateIndex = atr->rateIndex;
    inf->bitRate = bitRate;
    inf->vbvSiz = vbvSiz;
}

s32 sfmpv_FirstPicAtr(SfdHandle* self, void* mpv, SfdMpvPicAtr* atr, SJCK* ck) {
    SfdMpvSession* shc = self->trn[2].hdr;
    SfdPicInf* inf = &self->picInf;
    s32 bitRate;
    s32 vbv;
    s32 avg;
    s32 max;

    if (inf->bitRate != 0) {
        return 0;
    }
    if (MPV_GetBitRate(mpv, &bitRate) != 0) {
        return SFLIB_SetErr(self, 0xff000f16);
    }
    MPV_GetVbvBufSiz(mpv, &vbv, &avg, &max);
    if (SFSET_GetCond(self, 0x3c) == 0) {
        shc->vbvLimit = 0;
    } else {
        s32 ring = SFBUF_GetRingBufSiz(self, 1);
        if (max == -1) {
            max = vbv;
        }
        shc->vbvLimit = (max < ring) ? max : ring;
    }
    sfmpv_SetMpvHd(self, bitRate, ck);
    sfmpv_SetPicInf(inf, atr, bitRate, vbv);
    return sfmpv_ChkBufSiz(self, inf);
}

// ---------------------------------------------------------------------------
// sfmpv_SetMpvHd
// ---------------------------------------------------------------------------
/* Header snapshot of the AV-playback object; only for the first picture */
static SfdAvpHdCopy* sfmpv_GetHdCopy(SfdHandle* self) {
    SfdAvp* avplay = self->see.avplay;
    SfdMpvSession* shc = self->trn[2].hdr;

    if (avplay == NULL) {
        return NULL;
    }
    if (shc->frmSeq > 0) {
        return NULL;
    }
    return &avplay->audHd;
}

void sfmpv_SetMpvHd(SfdHandle* self, s32 bitrate, SJCK* ck) {
    SfdAvpHdCopy* hd = sfmpv_GetHdCopy(self);

    if (hd != NULL && hd->state == 0) {
        SfdHdImage* image = &hd->image;
        image->size = (ck->len < 0x200) ? ck->len : 0x200;
        MEM_Copy(image->data, ck->data, image->size);
        if (bitrate == 0x3ffff) {
            hd->byteRate = 0;
            hd->timeUnit = 0;
        } else {
            hd->byteRate = bitrate * 50;
            hd->timeUnit = 1;
        }
        hd->ttuBase = self->tim.ttuBase;
        hd->state = 1;
    }
}

// ---------------------------------------------------------------------------
// sfmpv_ChkBufSiz
// ---------------------------------------------------------------------------
/* Picture buffers hold whole macroblocks; every line starts on a cache line */
#define SFMPV_ALIGN16(n) (((n) + 15) / 16 * 16)
#define SFMPV_ALIGN32(n) (((n) + 31) / 32 * 32)

/* Bytes of one picture: three planes plus one cache line */
static s32 sfmpv_CalcFrmSiz(s32 w, s32 h) {
    s32 ypitch = SFMPV_ALIGN32(w);
    s32 cpitch = SFMPV_ALIGN32(w / 2);

    return h * ypitch + (h / 2) * cpitch * 2 + 32;
}

/* Reference planes of a width x height picture: the forward and backward pictures share
 * one layout */
static void sfmpv_CalcRefPlane(SfdYccPlane* fwdPlane, SfdYccPlane* bwdPlane, SfdFrame* fwd,
                               SfdFrame* bwd, s32 width, s32 height) {
    s32 w = SFMPV_ALIGN16(width);
    s32 h = SFMPV_ALIGN16(height);
    s32 ypitch = SFMPV_ALIGN32(w);
    s32 cpitch = SFMPV_ALIGN32(w / 2);

    fwdPlane->ypitch = ypitch;
    fwdPlane->cpitch = cpitch;
    fwdPlane->y = fwd->picBuf;
    bwdPlane->cpitch = cpitch;
    bwdPlane->ypitch = ypitch;
    fwdPlane->cb = fwdPlane->y + h * ypitch;
    fwdPlane->cr = fwdPlane->cb + (h / 2) * cpitch;
    bwdPlane->y = bwd->picBuf;
    bwdPlane->cb = bwdPlane->y + h * ypitch;
    bwdPlane->cr = bwdPlane->cb + (h / 2) * cpitch;
}

/* Planes of the two reference frame buffers for w x h pictures. `int` and not s32: retail
 * computes the pitches again here instead of reusing those of sfmpv_CalcFrmSiz() */
static void sfmpv_CalcRfbPlane(SfdYccPlane* plane, u8* const* adr, int w, int h) {
    int ypitch = SFMPV_ALIGN32(w);
    int cpitch = SFMPV_ALIGN32(w / 2);

    plane[0].ypitch = ypitch;
    plane[0].cpitch = cpitch;
    plane[0].y = adr[0];
    plane[0].cb = plane[0].y + h * ypitch;
    plane[0].cr = plane[0].cb + (h / 2) * cpitch;
    plane[1].ypitch = ypitch;
    plane[1].cpitch = cpitch;
    plane[1].y = adr[1];
    plane[1].cb = plane[1].y + h * ypitch;
    plane[1].cr = plane[1].cb + (h / 2) * cpitch;
}

s32 sfmpv_ChkBufSiz(SfdHandle* self, SfdPicInf* inf) {
    s32 w;
    s32 h;
    s32 maxSiz;
    s32 siz;
    SfdFrame* frames = self->frames;
    s32 maxNum = self->para.para.numFrm;
    SfdMpvSession* shc = self->trn[2].hdr;
    u8* frmAdr;
    s32 num;
    s32 i;

    w = SFMPV_ALIGN16(self->para.para.width);
    h = SFMPV_ALIGN16(self->para.para.height);
    maxSiz = sfmpv_CalcFrmSiz(w, h);
    w = SFMPV_ALIGN16(inf->width);
    h = SFMPV_ALIGN16(inf->height);
    siz = sfmpv_CalcFrmSiz(w, h);
    if (siz * 2 > maxSiz * 2) {
        return SFLIB_SetErr(self, 0xff000f17);
    }
    frmAdr = self->para.para.frmAdr;
    if (frmAdr == NULL) {
        num = maxNum;
    } else {
        /* how many pictures of this size fit into the pool */
        for (num = 1; num <= 16; num++) {
            if (num * siz > maxNum * maxSiz) {
                num--;
                break;
            }
        }
        if (num < maxNum) {
            return SFLIB_SetErr(self, 0xff000f17);
        }
        self->para.rfbAdr[0] = self->para.para.rfbAdr;
        self->para.rfbAdr[1] = self->para.para.rfbAdr + siz;
        for (i = 0; i < num; i++) {
            self->para.frmAdr[i] = frmAdr + i * siz;
        }
    }
    sfmpv_CalcRfbPlane(shc->plane, self->para.rfbAdr, w, h);
    if (self->field_0x0040 == 3) {
        num = (num < 14) ? num : 14;
        self->frameCount = num + 2;
        sfmpv_InitFrmObj(&frames[0], &self->para.rfbAdr[0], 2);
        sfmpv_InitFrmObj(&frames[2], &self->para.frmAdr[0], num);
    } else {
        num = (num < 16) ? num : 16;
        self->frameCount = num;
        sfmpv_InitFrmObj(&frames[0], &self->para.frmAdr[0], num);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_IsSkip
// ---------------------------------------------------------------------------
static s32 sfmpv_IsBeforeSeekTime(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &tim->ttuC;
    SfdTimTtu* start = &tim->ttuE;

    if (self->see.seek.time < 0) {
        return 0;
    }
    if (start->flag != 0) {
        return 0;
    }
    return UTY_CmpTime(self->see.seek.time, self->see.seek.timeUnit, ttu->time, ttu->unit) == 0;
}

static s32 sfmpv_IsSkipPtype(SfdHandle* self, s32 type) {
    s32 cond;

    switch (type) {
    case 1:
        cond = self->cond[2];
        break;
    case 2:
        cond = self->cond[3];
        break;
    case 3:
        cond = self->cond[4];
        break;
    default:
        return 1;
    }
    return cond == 0;
}

/* Pictures whose references were lost by a seek */
static s32 sfmpv_IsDefect(SfdHandle* self, s32 type) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 defect = 0;

    switch (shc->state) {
    case 2:
        if (type == 2 || type == 3) {
            defect = 1;
        }
        break;
    case 3:
        if (type == 3) {
            defect = 1;
        }
        break;
    }
    return defect;
}

#define SFMPV_TRACE_SKIP(self, reason)                                             \
    if (gpSfdCoreTraceCb != NULL) {                                                \
        sTraceSfdIsSkip.entry.args[0].value = (self);                              \
        sTraceSfdIsSkip.entry.args[1].value = (reason);                            \
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdIsSkip.entry);   \
    }

s32 sfmpv_IsSkip(SfdHandle* self, SJCK* ck) {
    SfdMpvSession* shc = self->trn[2].hdr;
    SfdMpvPicAtr* atr = &shc->picAtr;
    u32 skipCount;
    s32 type;
    s32 skip;

    if (SFSET_GetCond(self, 0x2f) == 1) {
        return 1;
    }
    skip = SFSEEKI_IsSkip(self, &skipCount);
    if (skipCount != 0) {
        return skip;
    }
    if (SFSET_GetCond(self, 0x27) == 1) {
        return 0;
    }
    if (atr->field_0x58 != 0) {
        return shc->field_0x0f4;
    }
    type = atr->type;
    if (sfmpv_IsBeforeSeekTime(self) != 0) {
        SFMPV_TRACE_SKIP(self, "before seek time");
        skip = 1;
    } else if (sfmpv_IsSkipPtype(self, type) != 0) {
        SFMPV_TRACE_SKIP(self, "ptype");
        skip = 1;
    } else if (sfmpv_IsEmptyBpic(self, type, ck) != 0) {
        SFMPV_TRACE_SKIP(self, "empty B");
        skip = 1;
    } else if (sfmpv_IsDefect(self, type) != 0) {
        SFMPV_TRACE_SKIP(self, "defect");
        skip = 1;
    } else if (sfmpv_IsLate(self, type) != 0) {
        SFMPV_TRACE_SKIP(self, "late");
        skip = 1;
    } else {
        skip = 0;
    }
    sfmpv_UpdateDefect(self, atr, skip);
    return skip;
}

// ---------------------------------------------------------------------------
// sfmpv_UpdateDefect
// ---------------------------------------------------------------------------
void sfmpv_UpdateDefect(SfdHandle* self, SfdMpvPicAtr* frm, s32 mode) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    s32 flg = shc->state;
    if (shc->repFld != 0) {
        s32 a;
        s32 b;
        MPV_GetLinkFlg(mpv, (u32*)&a, (u32*)&b);
        if (a == 1) {
            flg = 5;
        } else {
            if (self->tim.ttuE.flag == 0 && SFSET_GetCond(self, 0x49) == 1) {
                b = 1;
            }
            if (b == 1) {
                flg = 2;
            }
        }
    }
    if (mode == 1) {
        u32 v = (u32)frm->type;
        if (v - 1 <= 1) {
            flg = 2;
        }
    }
    shc->state = flg;
}

// ---------------------------------------------------------------------------
// sfmpv_IsEmptyBpic
// ---------------------------------------------------------------------------
s32 sfmpv_IsEmptyBpic(SfdHandle* self, s32 type, SJCK* ck) {
    if (SFSET_GetCond(self, 7) != 0) {
        return 0;
    }
    if (type == 3) {
        s32 r = MPV_IsEmptyBpic(ck->data, ck->len,
                                self->picInf.field_0x08 * self->picInf.field_0x0c);
        if (r != 0) {
            self->plyInf.emptyB += 1;
        }
        return r;
    }
    if (type == 2) {
        s32 r = MPV_IsEmptyPpic(ck->data, ck->len,
                                self->picInf.field_0x08 * self->picInf.field_0x0c);
        if (r != 0) {
            self->plyInf.field_0x14 += 1;
        }
        return r;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_IsLate
// ---------------------------------------------------------------------------
s32 sfmpv_IsLate(SfdHandle* self, s32 type) {
    s32 t;
    s32 e8v;
    SfdTim* tc;
    SfdMpvSession* shc = self->trn[2].hdr;
    void* fn;
    s32 r;
    s32 c;
    s32 d;
    s32 a;
    s32 b;
    tc = &self->tim;
    if (tc->ttuE.flag == 0) {
        t = 0;
    } else {
        t = (tc->ttuC.time - tc->ttuE.time) + tc->concat.time;
    }
    fn = tc->field_0x018;
    e8v = tc->ttuC.unit;
    if (fn != 0) {
        return ((s32 (*)(void*, s32, s32, s32))fn)(self, type, t, e8v);
    }
    if (type == 1) {
        SFTIM_UpdateItime(tc, t);
    }
    if ((u32)(type - 1) <= 1) {
        t = SFTIM_GetNextItime(tc, t);
    }
    SFTIM_GetSpeed(self, &a, &b);
    if (a <= b && shc->field_0x00c >= (s32)self->cond[38]) {
        return 0;
    }
    SFTIM_GetTime(self, &c, &d);
    if (c < 0) {
        return 0;
    }
    r = UTY_CmpTime(c, d, t - (e8v * (s32)self->cond[42]) / (s32)self->cond[43], e8v);
    if (r != 0) {
        return 0;
    }
    shc->field_0x00c += 1;
    return 1;
}

// ---------------------------------------------------------------------------
// sfmpv_SkipFrm
// ---------------------------------------------------------------------------
static void sfmpv_SaveSkipTtu(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* ttu = &tim->ttuC;
    SfdTimTtu* late = &tim->ttuD;

    if (ttu->time < tim->ttuE.time) {
        *late = *ttu;
    }
}

s32 sfmpv_SkipFrm(SfdHandle* self, SJ sj) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    s32 flow;
    s32 len;
    s32 ret;

    sfmpv_SaveSkipTtu(self);
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    ret = MPV_SkipFrmSj(mpv, sj);
    len = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    ret = sfmpv_ChkMpvErr(self, ret, len, 0xff000f07);
    sfmpv_AddRtot(self, len);
    if (ret != 0) {
        return ret;
    }
    if (shc->picAtr.field_0x58 == 0) {
        shc->field_0x0f4 = 1;
    }
    SFPLY_AddSkipPic(self, 1, shc->picAtr.type);
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_DecodeFrm
// ---------------------------------------------------------------------------
s32 sfmpv_DecodeFrm(SfdHandle* self, SJ sj) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    SfdMpvPicAtr* atr = &shc->picAtr;
    SfdMpvFrmPara para;
    SfdFrame* frm;
    s32 len;
    s32 refA;
    s32 refB;
    s32 flow;
    s32 ret;
    s64 tmr;

    if (sfmpv_SetFrmPara(self, atr, &para, &frm) != 0) {
        return 0;
    }
    fn_803C9948(self, shc, &refA, &refB);
    {
        SfdPicUsrBand* band = frm->band;
        memcpy(band->adr, self->picUsr.decBuf, self->picUsr.decSiz);
        band->siz = self->picUsr.decSiz;
    }
    sfmpv_SetStartTtu(self);
    tmr = SFTMR_GetTmr(self);
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    if (gpSfdCoreTraceCb != NULL) {
        sTraceDecodeFrm.entry.args[0].value = mpv;
        sTraceDecodeFrm.entry.args[1].value = &atr->type;
        sTraceDecodeFrm.entry.args[2].value = &atr->field_0x30;
        sTraceDecodeFrm.entry.args[3].value = &atr->field_0x68;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceDecodeFrm.entry);
    }
    ret = MPV_DecodeFrmSj(mpv, sj, &para);
    len = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    if (gpSfdCoreTraceCb != NULL) {
        sTraceDecodeFrm.exit.args[0].value = &len;
        sTraceDecodeFrm.exit.args[1].value = &para.numErr;
        sTraceDecodeFrm.exit.args[2].value = &para.field_0x3c;
        sTraceDecodeFrm.exit.args[3].value = &para.numSlice;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceDecodeFrm.exit);
    }
    SFTMR_AddTsum(&self->decTsum[atr->type], SFTMR_GetTmr(self) - tmr);
    self->err.field_0x0c += para.numErr;
    self->err.field_0x10 += para.field_0x3c;
    ret = sfmpv_ChkMpvErr(self, ret, len, 0xff000f06);
    sfmpv_AddRtot(self, len);
    if (ret != 0) {
        SFMPVF_FreeFrm(frm);
        return ret;
    }
    if (len > 0) {
        frm->ttu = self->tim.ttuC;
        sfmpv_SetFrmTime(&self->tim, frm);
        frm->order = shc->frmSeq;
        frm->field_0x4c = para.numErr + refA + shc->field_0x0fc;
        frm->field_0x50 = para.field_0x3c + refB;
        frm->field_0x100 = para.numSlice;
        if (shc->cur == NULL) {
            shc->state = (shc->state == 2) ? 3 : 5;
        }
        if (atr->field_0x38 != 3 && shc->cur == NULL) {
            shc->cur = frm;
        } else {
            shc->cur = NULL;
        }
        shc->field_0x0f4 = 0;
        shc->field_0x0f8 = 0;
        if (shc->cur == NULL) {
            if (self->field_0x0040 == 3 && (atr->type == 1 || atr->type == 2)) {
                SFMPVF_RefStbyFrm(frm);
            } else {
                SFMPVF_StbyFrm(frm);
            }
            MPV_GetDctCnt(mpv, (u32*)&self->plyInf.dctCnt, (u32*)&self->plyInf.field_0x0c);
            shc->field_0x00c = 0;
        }
        SFPLY_AddDecPic(self, 1, atr->type);
        self->execFlg = 1;
    } else {
        if (shc->cur == NULL) {
            SFMPVF_FreeFrm(frm);
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_SetFrmPara
// ---------------------------------------------------------------------------
s32 sfmpv_SetFrmPara(SfdHandle* self, SfdMpvPicAtr* atr, SfdMpvFrmPara* para, SfdFrame** out) {
    SfdMpvSession* shc = self->trn[2].hdr;

    if (shc->cur != NULL) {
        *out = shc->cur;
    } else {
        *out = SFMPVF_AllocFrm(self);
        if (*out == NULL) {
            self->plyInf.field_0x2c = 1;
            if (gpSfdCoreTraceCb != NULL) {
                sTraceSfdWaitRelFrm.entry.args[0].value = self;
                gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdWaitRelFrm.entry);
            }
            return -1;
        }
    }
    (*out)->field_0x0c = atr->width;
    (*out)->field_0x0e = atr->height;
    (*out)->field_0x10 = atr->mbWidth;
    (*out)->field_0x12 = atr->mbHeight;
    (*out)->field_0x14 = atr->type;
    (*out)->picAtr = *atr;
    (*out)->field_0xe8 = shc->picPts;
    (*out)->field_0xF0 = atr->field_0x34;
    (*out)->field_0xF4 = atr->field_0x30;
    (*out)->field_0xF8 = atr->field_0x68;
    (*out)->field_0xFC = (atr->field_0x5f == 1);
    if (self->fhd.info.active != 0 && self->fhd.info.video[5] != 0 && self->fhd.info.video[12] == 1) {
        (*out)->field_0xFC = 1;
    }
    if (self->field_0x0040 == 3) {
        SfdFrame* fwd;
        SfdFrame* bwd;
        s32 width;
        s32 height;

        if ((atr->type == 1 || atr->type == 2) && shc->cur == NULL) {
            if (shc->refTerm != NULL) {
                SFMPVF_EndRefFrm(shc->refTerm);
            }
            shc->refTerm = shc->refPrev;
            shc->refPrev = *out;
        }
        width = atr->width;
        height = atr->height;
        fwd = shc->refTerm;
        bwd = shc->refPrev;
        if (bwd == NULL) {
            bwd = *out;
        }
        if (fwd == NULL) {
            fwd = bwd;
        }
        sfmpv_CalcRefPlane(&para->plane[0], &para->plane[1], fwd, bwd, width, height);
    } else {
        SfdYccPlane* plane;
        if (atr->type == 1 || atr->type == 2) {
            shc->planeSelA ^= 1;
            shc->planeSelB ^= 1;
            shc->refPrev = *out;
        }
        plane = shc->plane;
        para->plane[0] = plane[shc->planeSelA];
        para->plane[1] = plane[shc->planeSelB];
    }
    para->picBuf = (*out)->picBuf;
    para->picAtr = &(*out)->picAtr;
    para->numErr = 0;
    para->field_0x3c = 0;
    para->numSlice = 0;
    self->plyInf.field_0x2c = 0;
    return 0;
}

// ---------------------------------------------------------------------------
// fn_803C9948
// ---------------------------------------------------------------------------
void fn_803C9948(SfdHandle* a, SfdMpvSession* b, s32* out1, s32* out2) {
    s32 v1 = 0;
    s32 v2 = 0;
    if (a->field_0x0040 == 3) {
        switch (b->picAtr.type) {
        case 2: {
            SfdFrame* p = b->refTerm;
            if (p != NULL) {
                v1 = p->field_0x4c;
                v2 = p->field_0x50;
            }
            break;
        }
        case 3: {
            SfdFrame* p = b->refTerm;
            if (p != NULL) {
                v1 = p->field_0x4c;
                v2 = p->field_0x50;
            }
            SfdFrame* q = b->refPrev;
            if (q != NULL) {
                v1 += q->field_0x4c;
                v2 += q->field_0x50;
            }
            break;
        }
        }
    }
    *out1 = v1;
    *out2 = v2;
}

// ---------------------------------------------------------------------------
// sfmpv_SetStartTtu
// ---------------------------------------------------------------------------
static s32 sfmpv_IsAfterSeek(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 keep = 0;

    switch (shc->state) {
    case 2:
        keep = 1;
        break;
    case 3:
        keep = 1;
        break;
    }
    return keep;
}

void sfmpv_SetStartTtu(SfdHandle* self) {
    SfdTim* tim = &self->tim;
    SfdTimTtu* base = &tim->ttuBase;
    SfdTimTtu* cur = &tim->ttuC;
    SfdTimTtu* start = &tim->ttuE;
    SfdTc tc;
    s32 time;
    s32 unit;

    if (start->flag != 0) {
        return;
    }
    tc = cur->tc;
    if (sfmpv_IsAfterSeek(self) == 0 && self->cond[4] != 0) {
        tc.tempRef = 0;
    }
    SFTIM_Tc2Time(&tc, &time, &unit);
    start->tc = tc;
    start->time = time - base->time;
    start->unit = unit;
    start->flag = 1;
}

// ---------------------------------------------------------------------------
// sfmpv_GoDdelim
// ---------------------------------------------------------------------------
s32 sfmpv_GoDdelim(SfdHandle* self, SJ sj, u32 mask) {
    s32 n;
    s32 found;
    s32 i;
    SfdRingInf inf;
    u8* r;
    u32 type;
    u32 m;

    m = mask;
    if (SFBUF_RingGetRead(self, self->trn[2].bufIdx, &inf) != 0) {
        return 0;
    }
    if (inf.ck[0].len == 0) {
        return 0;
    }
    r = sfmpv_SearchDelim(&inf, m, &type);
    if (r == 0) {
        n = inf.ck[0].len + inf.ck[1].len - 3;
        n = (n > 0) ? n : 0;
    } else {
        if (inf.ck[0].data <= r && r < inf.ck[0].data + inf.ck[0].len) {
            n = (s32)(r - inf.ck[0].data);
        } else if (inf.ck[1].data <= r && r < inf.ck[1].data + inf.ck[1].len) {
            n = (s32)(inf.ck[0].len + (r - inf.ck[1].data));
        } else {
            n = 0;
        }
    }
    SFBUF_RingAddRead(self, self->trn[2].bufIdx, n);
    /* scan up to min(n,3) bytes of the (possibly two-segment) ring for a
     * nonzero byte; a nonzero byte means the skipped chunk carries data */
    found = 0;
    for (i = 0; i < (n < 3 ? n : 3); i++) {
        u8* p;
        if (i < inf.ck[0].len) {
            p = inf.ck[0].data + i;
        } else {
            p = inf.ck[1].data + (i - inf.ck[0].len);
        }
        if (*(s8*)p != 0) {
            found = 1;
            break;
        }
    }
    if (found != 0) {
        self->plyInf.mpvDiscarded += n;
    }
    self->plyInf.mpvConsumed += n;
    return n;
}

// ---------------------------------------------------------------------------
// SFMPV_Create
// ---------------------------------------------------------------------------
s32 SFMPV_Create(SfdHandle* self) {
    SfdMpvSession* shc;
    void* mpv;
    s32 r;
    if (SFSET_GetCond(self, 5) == 0) {
        return 0;
    }
    shc = &self->mpvSession;
    self->trn[2].hdr = shc;
    r = sfmpv_InitInf(self, shc);
    if (r != 0) {
        return r;
    }
    mpv = (void*)MPV_Create();
    if (mpv == NULL) {
        return SFLIB_SetErr(0, 0xff000f0a);
    }
    if (MPV_SetErrFunc(mpv, sfmpv_ErrFn, self) != 0) {
        MPV_Destroy(mpv);
        return SFLIB_SetErr(0, 0xff000f0b);
    }
    MPV_SetCond(mpv, 1, SFSET_GetCond(self, 0));
    MPV_SetCond(mpv, 2, SFSET_GetCond(self, 1));
    MPV_SetCond(mpv, 6, self->field_0x0040);
    shc->mpv = mpv;
    if (SFPLY_GetResetFlg() != 0) {
        SFMPVF_ResetPicUsrBuf(self);
    }
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_InitInf
// ---------------------------------------------------------------------------
s32 sfmpv_InitInf(SfdHandle* self, SfdMpvSession* shc) {
    s32 r;
    s32 i;
    r = SFMPVF_ReadGlobalMpvPara(self);
    if (r != 0) {
        return r;
    }
    shc->mpv = NULL;
    self->curFrame = 0;
    shc->state = 5;
    shc->pattern = 0xc0;
    shc->planeSelB = 1;
    shc->planeSelA = 0;
    self->termFlag = 0;
    shc->refTerm = NULL;
    shc->refPrev = NULL;
    shc->cur = NULL;
    shc->field_0x0f4 = 0;
    shc->field_0x0f8 = 0;
    shc->field_0x0fc = 0;
    sfmpv_InitFrmObj(&self->frames[0], &self->para.frmAdr[0], 0x10);
    shc->field_0x00c = 0;
    shc->frmSeq = 0;
    UTY_MemsetDword((u32*)&shc->picAtr, -1, 0x20);
    shc->pts = -1;
    shc->repFld = 0;
    shc->vbvLimit = 0x7fffffff;
    shc->ptsRun.tempRef = 0;
    shc->ptsRun.count = 0;
    shc->ptsRun.maxRef = 0;
    shc->ptsRun.last.pts = -1;
    shc->ptsRun.last.pos = 0;
    shc->ptsRun.last.size = -1;
    SFMPVF_InitPicUsr(&self->picUsr);
    for (i = 0; i < 16; i++) {
        self->frames[i].band = &self->picUsr.band[i];
    }
    shc->picPts = -1;
    return 0;
}

// ---------------------------------------------------------------------------
// sfmpv_InitFrmObj
// ---------------------------------------------------------------------------
void sfmpv_InitFrmObj(SfdFrame* frm, u8* const* adr, s32 count) {
    u8* const* q = adr;
    s32 i;
    for (i = 0; i < count; i++) {
        frm->state = 0;
        frm->field_0x04 = 0;
        frm->field_0x0c = 0;
        frm->field_0x0e = 0;
        frm->field_0x10 = 0;
        frm->field_0x12 = 0;
        frm->field_0x14 = 5;
        SFTIM_InitTtu(&frm->ttu, 0);
        frm->picBuf = *q;
        frm->time = 0;
        frm->timeUnit = 1;
        frm->field_0x4c = 0;
        frm->field_0x50 = 0;
        frm->order = 0;
        frm->field_0x58 = 0;
        frm->field_0x5c = 0;
        frm->dispId = -1;
        UTY_MemsetDword((u32*)&frm->picAtr, -1, 0x20);
        frm->field_0xe8 = -1;
        frm->field_0xF0 = 0;
        frm->field_0xF4 = 0;
        frm->field_0xF8 = 0;
        frm->field_0xFC = 0;
        frm->field_0x100 = 0;
        frm++;
        q += 1;
    }
}

// ---------------------------------------------------------------------------
// sfmpv_ErrFn
// ---------------------------------------------------------------------------
void sfmpv_ErrFn(s32 val, u32 err) {
    u32 tmp = err + 3;
    if (tmp <= 1 || err == 0) {
        return;
    }
    if ((err & 0xFFFF0000) == 0xFF040000)
        fn_803C34F8(val, err);
    else
        SFLIB_SetErr((void*)val, err);
}

// ---------------------------------------------------------------------------
// SFMPV_Destroy
// ---------------------------------------------------------------------------
s32 SFMPV_Destroy(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    void* mpv = shc->mpv;
    if (mpv == NULL) {
        return 0;
    }
    SFMPVF_WriteGlobalMpvPara(self);
    if (MPV_Destroy(mpv) != 0) {
        return SFLIB_SetErr(self, 0xff000f0c);
    }
    shc->mpv = NULL;
    return 0;
}

// ---------------------------------------------------------------------------
// SFMPV_RequestStop
// ---------------------------------------------------------------------------
int SFMPV_RequestStop(SfdHandle* self) {
    void* p;
    int result;

    p = ((SfdMpvSession*)self->trn[2].hdr)->mpv;
    if (p == NULL) {
        result = 0;
    } else {
        MPV_RequestStop(p);
        result = 0;
    }
    return result;
}

int SFMPV_Start(void) { return 0x0; }

int SFMPV_Stop(void) { return 0x0; }

int SFMPV_Pause(void) { return 0x0; }

s32 SFMPV_GetWrite(void* h) {
    return SFLIB_SetErr(h, 0xff000f0d);
}

s32 SFMPV_AddWrite(void* h) {
    return SFLIB_SetErr(h, 0xff000f0d);
}

void SFMPVF_GetRead(void* self, void* a, void* b, void* cb);
void SFMPV_GetRead(void* self, void* a, void* b) {
    SFMPVF_GetRead(self, a, b, sfmpv_SetFrmInf);
}

// ---------------------------------------------------------------------------
// sfmpv_SetFrmInf
// ---------------------------------------------------------------------------
void sfmpv_SetFrmInf(SfdHandle* self, SfdFrame* frm, SfdFrmInfo* info) {
    info->field_0x00 = frm->picAtr.width;
    info->field_0x04 = frm->picAtr.height;
    info->field_0x08 = frm->picAtr.mbWidth;
    info->field_0x0c = frm->picAtr.mbHeight;
    info->field_0x10 = frm->picAtr.type;
    info->time = frm->time;
    info->timeUnit = frm->timeUnit;
    info->codecId = self->field_0x0040;
    info->picBuf = frm->picBuf;
    info->field_0x24 = frm->field_0x4c;
    info->field_0x28 = frm->field_0x50;
    info->field_0x2c = frm->order;
    info->field_0x30 = frm->field_0x58;
    info->field_0x34 = frm->field_0x5c;
    info->picUsr = frm->band;
    info->field_0x3c = frm->picAtr.field_0x40;
    info->field_0x40 = frm->picAtr.field_0x44;
    if (frm->picAtr.field_0x40 == 0) {
        info->field_0x48 = 2;
    } else {
        info->field_0x48 = 1;
    }
    info->field_0x50 = frm->field_0xe8;
    info->field_0x58 = frm->picAtr.field_0x38;
    info->field_0x5c = frm->picAtr.field_0x3c;
    info->field_0x60 = frm->picAtr.field_0x48;
    info->field_0x64 = frm->picAtr.field_0x4c;
    info->field_0x68 = frm->picAtr.field_0x50;
    info->field_0x6a = frm->picAtr.field_0x52;
    info->field_0x6c = frm->picAtr.field_0x55;
    info->field_0x6d = frm->picAtr.field_0x56;
    info->field_0x6e = frm->picAtr.field_0x57;
    info->field_0x6f = frm->picAtr.field_0x59;
    info->field_0x70 = frm->picAtr.field_0x5a;
    info->field_0x71 = frm->picAtr.field_0x5b;
    info->field_0x72 = frm->picAtr.field_0x5c;
    info->field_0x73 = frm->picAtr.field_0x5d;
    info->field_0x74 = frm->picAtr.field_0x5e;
    info->field_0x75 = frm->picAtr.field_0x5f;
    info->field_0x76 = frm->picAtr.field_0x60;
    info->field_0x77 = frm->picAtr.field_0x61;
    info->field_0x78 = frm->picAtr.field_0x62;
    info->field_0x79 = frm->picAtr.field_0x63;
    info->field_0x7a = frm->picAtr.field_0x64;
    info->field_0x7c = frm->field_0x100;
}

void SFMPV_AddRead(void) { SFMPVF_AddRead(); }

// ---------------------------------------------------------------------------
// SFMPV_Seek
// ---------------------------------------------------------------------------
s32 SFMPV_Seek(SfdHandle* self) {
    SfdMpvSession* shc = self->trn[2].hdr;
    s32 out;
    s32 r = sfmpv_ReprocessShc(self, shc, &out);
    if (r != 0) {
        return r;
    }
    shc->state = 2;
    if (!(out != 0 && SFSET_GetCond(self, 0x30) != 0)) {
        shc->pattern = 0xc0;
    } else {
        shc->pattern = 0xc8;
    }
    return 0;
}

int fn_803CA368(void) { return 0x0; }

// ---------------------------------------------------------------------------
// sfmpv_ReprocessShc
// ---------------------------------------------------------------------------
s32 sfmpv_ReprocessShc(SfdHandle* self, SfdMpvSession* shc, s32* out) {
    void* mpv;
    SfdAvpHdCopy* hd;
    SfdHdImage* image;
    SJCK ck;
    s32 nbyte;

    *out = 0;
    hd = sfmpv_GetHdCopy(self);
    if (hd == NULL) {
        return 0;
    }
    if (hd->state == 0) {
        return 0;
    }
    mpv = shc->mpv;
    self->tim.ttuBase = hd->ttuBase;
    image = &hd->image;
    ck.data = image->data;
    ck.len = image->size;
    if (MPV_DecodePicAtr(mpv, &ck, &nbyte) != 0) {
        return SFLIB_SetErr(self, 0xff000f1b);
    }
    *out = 1;
    return 0;
}

// sfd_adxt.c - Sofdec audio decode transfer module on top of the ADXT decoder

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_types.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_buf.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_tst.h"
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"

#define SFADXT_BLK_SIZ 0x12  /* bytes of one ADX block */
#define SFADXT_BLK_SMPL 32   /* samples of one ADX block */

/* adx_tlk.c, adx_tsvr.c */
void ADXT_Init(void);
void ADXT_Finish(void);
ADXT_OBJ_* ADXT_Create(s32 maxNumChan, u8* work, s32 workSiz);
void ADXT_Destroy(ADXT_OBJ_* adxt);
void ADXT_StartSj(ADXT_OBJ_* adxt, SJ sj);
void ADXT_Stop(ADXT_OBJ_* adxt);
void ADXT_Pause(ADXT_OBJ_* adxt, s32 flg);
void ADXT_TermSupply(ADXT_OBJ_* adxt);
s32 ADXT_GetStat(ADXT_OBJ_* adxt);
s32 ADXT_GetErrCode(ADXT_OBJ_* adxt);
void ADXT_GetTime(ADXT_OBJ_* adxt, s32* time, s32* unit);
s32 ADXT_GetSfreq(ADXT_OBJ_* adxt);
s32 ADXT_GetNumSmpl(ADXT_OBJ_* adxt);
s32 ADXT_GetNumChan(ADXT_OBJ_* adxt);
void ADXT_SetOutPan(ADXT_OBJ_* adxt, s32 ch, s32 pan);
s32 ADXT_GetOutPan(ADXT_OBJ_* adxt, s32 ch);
void ADXT_SetOutVol(ADXT_OBJ_* adxt, s32 vol);
s32 ADXT_GetOutVol(ADXT_OBJ_* adxt);
void ADXT_SetTranspose(ADXT_OBJ_* adxt, s32 transpose, s32 cent);
void ADXT_SetSvrFreq(ADXT_OBJ_* adxt, s32 freq);
void ADXT_SetAutoRcvr(ADXT_OBJ_* adxt, s32 flg);
void ADXT_SetTimeOfst(ADXT_OBJ_* adxt, u32 ofst);
void ADXT_EntryFltFunc(ADXT_OBJ_* adxt, void* fn, void* arg);
s32 ADXT_DiscardSmpl(ADXT_OBJ_* adxt, s32 num);
s32 ADXT_InsertSilence(ADXT_OBJ_* adxt, s32 nchan, s32 nsmpl);
s32 ADXT_IsHeader(u8* buf, s32 size, s32* hdrSiz);
s32 ADXT_IsEndcode(u8* buf, s32 size, s32* endSiz);
void criware_eu_803878BC(ADXT_OBJ_* adxt, void* fmt);
void SFA_Init(void);
void SFA_Finish(void);
/* sj_rbf.c, sj_utl.c */
SJ SJRBF_Create(u8* buf, s32 size, s32 extra);
void SJ_SplitChunk(SJCK* ck, s32 size, SJCK* ck1, SJCK* ck2);
/* sofdec */
s32 SFLIB_SetErr(SfdHandle* self, u32 err_code);
s32 SFSET_GetCond(SfdHandle* self, u32 idx);
void SFSET_SetCond(SfdHandle* self, s32 idx, s32 val);
int SFHDS_GetMuxVerNum(SfdHandle* self);
s32 SFPLY_GetResetFlg(void);
s32 SFCON_WriteTotSmplQue(SfdHandle* self, s32 lastSmpl, s32 value);
int SFTIM_ChkRegularTime(SfdHandle* self, int* time, int* unit);
void SFTIM_SetTimeFn(SfdHandle* self, SfdGetTimeFn fn, u32 idx);
void SFTIM_GetTimeOneFrmVideo(SfdHandle* self, int* time, int* unit);
s32 SFTIM_GetAudioStartSample(SfdTim* tim, s32 sampleRate);
s32 SFTIM_GetVideoStartSample(SfdTim* tim, s32 sampleRate, s32* fixed);
void SFTIM_SetStartTime(SfdTim* tim, u32 time, u32 unit);
int UTY_MemsetDword(u32* dst, u32 val, int num);
int UTY_MulDiv(int a, int b, int c);
u64 UTY_GetTmr(void);
u64 UTY_GetTmrUnit(void);
void UTY_InitTmr(s32 id);
void UTY_FinishTmr(void);
void MEM_Copy(void* dst, const void* src, u32 size);
int memcmp(const void* s1, const void* s2, u32 size);
double log(double x);

extern SfdSys sSfdGlob;
extern SfdTraceCtx* gpSfdCoreTraceCb;
extern SfdTrcRec sTraceSfadxtExecServer;

int SFADXT_Init(void);
int SFADXT_Finish(void);
s32 SFADXT_ExecServer(SfdHandle* self);
s32 SFADXT_Create(SfdHandle* self);
s32 SFADXT_Destroy(SfdHandle* self);
int SFADXT_RequestStop(void);
s32 SFADXT_Start(SfdHandle* self);
s32 SFADXT_Stop(SfdHandle* self);
s32 SFADXT_Pause(SfdHandle* self, s32* mode);
s32 SFADXT_GetWrite(SfdHandle* self);
s32 SFADXT_AddWrite(SfdHandle* self);
s32 SFADXT_GetRead(SfdHandle* self);
s32 SFADXT_AddRead(SfdHandle* self);
s32 SFADXT_Seek(SfdHandle* self);
void sfadxt_CopyData(SfdHandle* self, u8* buf, s32 size, s32* used);
void sfadxt_AdjustSync(SfdHandle* self, u8* buf, s32 size, s32* used);
void sfadxt_ExcludeHdr(SfdHandle* self, u8* buf, s32 size, s32* used);
u8* sfadxt_SearchAlign(SfdHandle* self, u8* buf, s32 size);
void sfadxt_ExcludeSilence(SfdHandle* self, u8* buf, s32 size, s32* used);
void sfadxt_ChkTermFlg(SfdHandle* self, s32 readLen);
void sfadxt_SetAdxtHd(SfdHandle* self);
s32 sfadxt_InitInf(SfdHandle* self, SfdAdxtInf* inf);
s32 sfadxt_GetTime(SfdHandle* self, s32* time, s32* unit);

/* Audio decode transfer module interface */
const SfdTrIf SFD_tr_ad_adxt = {
    SFADXT_Init, SFADXT_Finish, SFADXT_ExecServer, SFADXT_Create,
    SFADXT_Destroy, SFADXT_RequestStop, SFADXT_Start, SFADXT_Stop,
    SFADXT_Pause, SFADXT_GetWrite, SFADXT_AddWrite, SFADXT_GetRead,
    SFADXT_AddRead, SFADXT_Seek, NULL,
};

/* One ADX block of silence */
const u8 sfadxt_silence[SFADXT_BLK_SIZ] = {0};

SfdAdxtPara sfadxt_para;
s32 sfadxt_adxterr;
s32 sfadxt_stat;
/* name-guess: the JP map has only lbl_8060A2C4 */
static void (*sfadxt_seekfn)(ADXT_OBJ_* adxt, s32 numChan, s32 sfreq, s32 numSmpl);

void SFADXT_SetOutPan(SfdHandle* self, s32 ch, s32 pan) {
    ADXT_SetOutPan(((SfdAdxtInf*)self->trn[3].hdr)->adxt, ch, pan);
}

s32 SFADXT_GetOutPan(SfdHandle* self, s32 ch) {
    return ADXT_GetOutPan(((SfdAdxtInf*)self->trn[3].hdr)->adxt, ch);
}

void SFADXT_SetOutVol(SfdHandle* self, s32 vol) {
    ADXT_SetOutVol(((SfdAdxtInf*)self->trn[3].hdr)->adxt, vol);
}

s32 SFADXT_GetOutVol(SfdHandle* self) {
    return ADXT_GetOutVol(((SfdAdxtInf*)self->trn[3].hdr)->adxt);
}

/* Plays at num / den of the recorded speed by transposing the decoder */
void SFADXT_SetSpeed(SfdHandle* self, s32 speed, s32 base) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;
    int transpose;
    int cent;

    if (adxt == NULL) {
        return;
    }
    if (base == 0) {
        speed = 1;
        base = 1;
    }
    if (speed == base) {
        transpose = 0;
        cent = 0;
    } else {
        float x = 1731.234009f *
                  (float)log((float)speed / (float)base);
        transpose = 0.01f * x;
        cent = transpose * 100;
        {
            /* floor-style cent rounding: nudge down by one cent when the
             * scaled remainder overshoots its truncated value */
            int m = 0.5f + (x - cent);
            if ((float)m > 0.5f + (x - cent)) {
                cent = (int)(0.5f + (x - cent)) - 1;
            } else {
                cent = (int)(0.5f + (x - cent));
            }
        }
    }
    ADXT_SetTranspose(adxt, transpose, cent);
    SFTST_SetSpeed(&self->tim.tst, speed, base);
}

void SFD_SetAdxtPara(SfdAdxtPara* para) {
    sfadxt_para.bufSiz = para->bufSiz;
    sfadxt_para.extSiz = para->extSiz;
    sfadxt_para.buf = (u8*)(((u32)para->buf + 0x1f) & ~0x1f);
    sfadxt_para.maxNumChan = para->maxNumChan;
    sfadxt_para.field_0x10 = para->field_0x10;
    sfadxt_para.workSiz = para->workSiz;
    sfadxt_para.work = (u8*)(((u32)para->work + 0x1f) & ~0x1f);
}

int SFADXT_Init(void) {
    ADXT_Init();
    SFA_Init();
    UTY_MemsetDword((u32*)&sfadxt_para, 0, sizeof(sfadxt_para) / 4);
    return 0;
}

int SFADXT_Finish(void) {
    SFA_Finish();
    ADXT_Finish();
    return 0;
}

/* ADXT filter hook: tells the concatenation control how much was decoded */
void criware_803BD518(SfdHandle* self, void* arg1, void* arg2, s32 value, s32 lastSmpl) {
    SFCON_WriteTotSmplQue(self, lastSmpl, value);
}

static void sfadxt_UpdateFlow(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    SJ sj;
    u32 readCnt;
    u32 writeCnt;

    SFBUF_RingGetSj(self, self->trn[3].bufIdx, &sj);
    SFBUF_GetFlowCnt(sj, &readCnt, &writeCnt);
    self->flowSrcRead = SFBUF_UpdateFlowCnt((u32)(self->flowSrcRead >> 32), (u32)self->flowSrcRead, readCnt);
    self->flowSrcWrite = SFBUF_UpdateFlowCnt((u32)(self->flowSrcWrite >> 32), (u32)self->flowSrcWrite, writeCnt);
    SFBUF_GetFlowCnt(w->sj, &readCnt, &writeCnt);
    self->flowAdxtRead = SFBUF_UpdateFlowCnt((u32)(self->flowAdxtRead >> 32), (u32)self->flowAdxtRead, readCnt);
    self->flowAdxtWrite = SFBUF_UpdateFlowCnt((u32)(self->flowAdxtWrite >> 32), (u32)self->flowAdxtWrite, writeCnt);
}

/* Hands the next piece of the input ring to the stream handler */
static s32 sfadxt_FeedSrc(SfdHandle* self, SfdAdxtInf* w, u8* buf, s32 size) {
    s32 used;
    s32 err;
    s32 ret;

    w->feed(self, buf, size, &used);
    err = SFBUF_RingAddRead(self, self->trn[3].bufIdx, used);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static s32 sfadxt_ReadSrc(SfdHandle* self, s32* readLen) {
    SfdAdxtInf* w = self->trn[3].hdr;
    SfdRingInf inf;
    u8* buf;
    s32 size;
    s32 ret;

    *readLen = 0;
    ret = SFBUF_RingGetRead(self, self->trn[3].bufIdx, &inf);
    buf = inf.ck[0].data;
    size = inf.ck[0].len;
    if (ret != 0) {
        return ret;
    }
    *readLen = size;
    ret = sfadxt_FeedSrc(self, w, buf, size);
    if (ret != 0) {
        return ret;
    }
    sfadxt_UpdateFlow(self);
    return ret;
}

/* Whether the decoder has enough data to start playing */
static s32 sfadxt_IsPrep(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;

    return ADXT_GetStat(w->adxt) == 3;
}

static void sfadxt_ChkPrepFlg(SfdHandle* self) {
    s32 bufIdx;
    s32 outIdx;

    outIdx = self->trn[3].termIdx;
    bufIdx = self->trn[3].bufIdx;
    if (SFBUF_GetPrepFlg(self, outIdx) != 1 && SFBUF_GetPrepFlg(self, bufIdx) == 1 &&
        sfadxt_IsPrep(self)) {
        SFBUF_SetPrepFlg(self, outIdx, 1);
    }
}

static void sfadxt_UpdateSvrFreq(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;
    s32 freq = SFSET_GetCond(self, 0x1b);

    if (w->svrFreq != freq) {
        w->svrFreq = freq;
        ADXT_SetSvrFreq(adxt, freq);
    }
}

s32 SFADXT_ExecServer(SfdHandle* self) {
    s32 ret;

    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfadxtExecServer.entry.args[0].value = self;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfadxtExecServer.entry);
    }
    if (SFSET_GetCond(self, 6) == 0) {
        ret = 0;
    } else if (SFBUF_GetTermFlg(self, self->trn[3].termIdx) == 1) {
        ret = 0;
    } else {
        s32 readLen;

        ret = sfadxt_ReadSrc(self, &readLen);
        sfadxt_ChkPrepFlg(self);
        sfadxt_ChkTermFlg(self, readLen);
        sfadxt_SetAdxtHd(self);
        sfadxt_UpdateSvrFreq(self);
    }
    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfadxtExecServer.exit.args[0].value = &self->flowSrcRead;
        sTraceSfadxtExecServer.exit.args[1].value = &self->flowSrcWrite;
        sTraceSfadxtExecServer.exit.args[2].value = &self->flowSkip;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfadxtExecServer.exit);
    }
    return ret;
}

/* Stream handler: copies the data to the ring buffer of the decoder */
void sfadxt_CopyData(SfdHandle* self, u8* buf, s32 size, s32* used) {
    SJCK ck;
    SJCK rest;
    SfdAdxtInf* w = self->trn[3].hdr;
    SJ sj = w->sj;
    u8* dst;
    s32 len;

    sj->vtbl->GetChunk(sj, SJ_FREE, w->para.bufSiz, &ck);
    dst = ck.data;
    len = (size < ck.len) ? size : ck.len;
    len = (len < 0x19000) ? len : 0x19000;
    MEM_Copy(dst, buf, len);
    if (len == 0) {
        sj->vtbl->UngetChunk(sj, SJ_FREE, &ck);
    } else {
        SJ_SplitChunk(&ck, len, &ck, &rest);
        sj->vtbl->PutChunk(sj, SJ_DATA, &ck);
        sj->vtbl->UngetChunk(sj, SJ_FREE, &rest);
    }
    w->copyLen += len;
    *used = len;
}

/* Header information kept for seeking, NULL once streams were concatenated */
static SfdAdxtSync* sfadxt_GetSync(SfdHandle* self) {
    SfdAvp* avplay = self->see.avplay;
    SfdAdxtInf* w = self->trn[3].hdr;

    if (avplay == NULL) {
        return NULL;
    }
    if (w->field_0x40 > 0) {
        return NULL;
    }
    return &avplay->adxtSync;
}

static s32 sfadxt_GetFmt(SfdHandle* self, s32* numChan, s32* sfreq) {
    SfdAdxtSync* sync = sfadxt_GetSync(self);

    if (sync == NULL) {
        return -1;
    }
    *numChan = sync->numChan;
    *sfreq = sync->sfreq;
    return 0;
}

/* Bytes of buf up to size before the end code */
static s32 sfadxt_CountBlk(u8* buf, s32 size, s32* endcode) {
    s32 pos;
    s32 endSiz;

    *endcode = 0;
    for (pos = 0; pos < size; pos += SFADXT_BLK_SIZ) {
        if (ADXT_IsEndcode(buf, SFADXT_BLK_SIZ, &endSiz)) {
            *endcode = 1;
            break;
        }
        buf += SFADXT_BLK_SIZ;
    }
    return pos;
}

/* Stream handler: cuts blocks or inserts silence until the audio starts at the
 * time the video does */
void sfadxt_AdjustSync(SfdHandle* self, u8* buf, s32 size, s32* used) {
    s32 audio;
    SfdAdxtInf* w;
    s32 sfreq;
    s32 cut;
    s32 endSiz;
    s32 video;
    s32 fixed;
    s32 numChan;
    s32 diff;
    SfdTim* tim = &self->tim;
    s32 endcode;

    *used = 0;
    w = self->trn[3].hdr;
    if (sfadxt_GetFmt(self, &numChan, &sfreq) != 0) {
        w->feed = sfadxt_CopyData;
        return;
    }
    audio = SFTIM_GetAudioStartSample(tim, sfreq);
    if (audio < 0) {
        return;
    }
    if (SFSET_GetCond(self, 5) == 0) {
        SFTIM_SetStartTime(tim, audio, sfreq);
        w->feed = sfadxt_CopyData;
        return;
    }
    video = SFTIM_GetVideoStartSample(tim, sfreq, &fixed);
    if (video < 0) {
        return;
    }
    SFTIM_SetStartTime(tim, video, sfreq);

    cut = 0;
    diff = video - audio - w->silenceSmpl;
    if (diff >= 0) {
        s32 frmSiz = numChan * SFADXT_BLK_SIZ;
        s32 rest = diff / SFADXT_BLK_SMPL * frmSiz;

        endcode = 0;
        if (rest > 0) {
            s32 numFrm = size / frmSiz;
            s32 lim = (numFrm * frmSiz < rest) ? numFrm * frmSiz : rest;

            cut = sfadxt_CountBlk(buf, lim, &endcode);
            rest -= lim;
            w->silenceSmpl += cut / frmSiz * SFADXT_BLK_SMPL;
        }
        if (rest <= 0 && fixed != 0) {
            w->feed = sfadxt_CopyData;
            endcode = ADXT_IsEndcode(buf, size, &endSiz);
        }
        if (endcode) {
            SFSET_SetCond(self, 6, 0);
        }
    } else if (fixed != 0) {
        s32 num = -diff / SFADXT_BLK_SMPL * SFADXT_BLK_SMPL;

        if (num > 0) {
            s32 ins = ADXT_InsertSilence(((SfdAdxtInf*)self->trn[3].hdr)->adxt, numChan, num);

            num -= ins;
            w->silenceSmpl -= ins;
        }
        if (num <= 0) {
            w->feed = sfadxt_CopyData;
        }
    }
    *used = cut;
    self->flowSkip += cut;
}

/* Stream handler: drops the ADX header */
void sfadxt_ExcludeHdr(SfdHandle* self, u8* buf, s32 size, s32* used) {
    SfdAdxtInf* w;
    s32 skip = 0;
    s32 hdrSiz;

    *used = 0;
    w = self->trn[3].hdr;
    if (size >= 0x120) {
        if (ADXT_IsHeader(buf, size, &hdrSiz)) {
            skip = hdrSiz;
        } else {
            /* old mux versions require scanning for the frame start */
            skip = (SFHDS_GetMuxVerNum(self) >= 0x6c) ? 0 : sfadxt_SearchAlign(self, buf, size) - buf;
        }
        w->feed = sfadxt_AdjustSync;
        *used = skip;
        self->flowSkip += skip;
    }
}

u8* sfadxt_SearchAlign(SfdHandle* self, u8* buf, s32 size) {
    u8 *scan_end;
    u8 *p;
    u8 *q;
    u8 *end;
    u8 *start;
    u8 *found;
    s32 flag;

    end = buf + size;
    p = buf;
    scan_end = p + 0x24;
    flag = 0;
    found = NULL;
    start = NULL;

    while (p < scan_end) {
        flag = 0;
        for (q = p; q < end; q += 0x12) {
            s32 ec;
            if ((s8)q[0] >= 0) {
                continue;
            }
            flag = 1;
            if (ADXT_IsEndcode(q, 0x12, &ec)) {
                if (found < q) {
                    found = q;
                    start = p;
                }
            }
            break;
        }
        if (!flag) {
            break;
        }
        p += 2;
    }
    if (flag) {
        if (start == NULL) {
            SFLIB_SetErr(self, 0xFF000C0A);
            return buf;
        }
        p = start;
    }
    return p;
}

/* Stream handler: drops the silence older muxers put in front */
void sfadxt_ExcludeSilence(SfdHandle* self, u8* buf, s32 size, s32* used) {
    SfdAdxtInf* w;
    s32 skip;
    s32 numChan;
    s32 sfreq;

    *used = 0;
    w = self->trn[3].hdr;
    if (SFHDS_GetMuxVerNum(self) >= 0x6c) {
        w->feed = sfadxt_ExcludeHdr;
        return;
    }
    for (skip = 0; skip < size - SFADXT_BLK_SIZ; skip += SFADXT_BLK_SIZ) {
        if (memcmp(buf, sfadxt_silence, SFADXT_BLK_SIZ) != 0) {
            w->feed = sfadxt_ExcludeHdr;
            break;
        }
        buf += SFADXT_BLK_SIZ;
    }
    *used = skip;
    self->flowSkip += skip;
    if (sfadxt_GetFmt(self, &numChan, &sfreq) == 0) {
        w->silenceSmpl += skip / (numChan * SFADXT_BLK_SIZ) * SFADXT_BLK_SMPL;
    }
}

void sfadxt_ChkTermFlg(SfdHandle* self, s32 readLen) {
    s32 stat;
    SfdAdxtInf* w;
    ADXT_OBJ_* adxt;
    s32 err;
    SfdTst* tst;

    tst = &self->tim.tst;
    w = self->trn[3].hdr;
    adxt = w->adxt;
    stat = ADXT_GetStat(adxt);
    err = ADXT_GetErrCode(adxt);

    /* publish the raw decoder error code for the EU-side error hook */
    if (err != 0)
        sfadxt_adxterr = err;

    /* condition 26 gates whether decoder errors are surfaced at all */
    if (SFSET_GetCond(self, 26) == 0)
        err = 0;

    if (err != 0) {
        switch (err) {
        case -1:
            SFLIB_SetErr(self, 0xFF000C08);
            break;
        case -2:
            SFLIB_SetErr(self, 0xFF000C09);
            break;
        default:
            SFLIB_SetErr(self, 0xFF000C07);
            break;
        }
    }

    /* stats 4/5 mean the decoder is stopping or stopped: cancel sync adjust */
    if ((u32)(stat - 4) <= 1)
        SFTST_SetAdjFlg(tst, 0);

    if (stat == 5 || err != 0)
        SFBUF_SetTermFlg(self, self->trn[3].termIdx, 1);
    /* last feed finished and nothing is buffered: terminate supply */
    if (SFBUF_GetTermFlg(self, self->trn[3].bufIdx) == 1 && readLen == 0) {
        ADXT_TermSupply(adxt);
        if (w->copyLen == 0)
            SFBUF_SetTermFlg(self, self->trn[3].termIdx, 1);
    }
}

/* Whether the decoder has read the ADX header */
static s32 sfadxt_IsDecInfo(ADXT_OBJ_* adxt) {
    return (u32)ADXT_GetStat(adxt) > 1;
}

/* Records the stream format for seeking once the decoder knows it */
void sfadxt_SetAdxtHd(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    SfdAdxtSync* sync = sfadxt_GetSync(self);
    ADXT_OBJ_* adxt;

    if (sync == NULL) {
        return;
    }
    if (sync->seek != 0) {
        return;
    }
    adxt = w->adxt;
    if (sfadxt_IsDecInfo(adxt)) {
        s32 rate;

        sync->sfreq = ADXT_GetSfreq(adxt);
        sync->numSmpl = ADXT_GetNumSmpl(adxt);
        sync->numChan = ADXT_GetNumChan(adxt);
        rate = sync->sfreq * sync->numChan;
        sync->byteRate = rate * 9 / 16;
        sync->timeUnit = 1;
        sync->seek = 1;
    }
}

/* Keeps the decoder silent until SFADXT_Start() */
static void sfadxt_WaitStart(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;

    w->waitStart = 1;
    ADXT_Pause(adxt, 1);
    SFTST_Pause(&self->tim.tst, 1);
}

s32 SFADXT_Create(SfdHandle* self) {
    SfdAdxtInf* inf;
    ADXT_OBJ_* adxt;
    SJ sj;
    s32 ret;
    SfdAoapIf* ao;

    if (SFSET_GetCond(self, 6) == 0) {
        return 0;
    }
    inf = &self->adxtInf;
    self->trn[3].hdr = inf;
    ret = sfadxt_InitInf(self, inf);
    if (ret != 0) {
        return ret;
    }
    if (SFPLY_GetResetFlg() != 1) {
        adxt = ADXT_Create(inf->para.maxNumChan, inf->para.work, inf->para.workSiz);
    } else {
        /* the decoder was kept over the reset */
        adxt = sSfdGlob.adxt;
    }
    if (adxt == NULL) {
        adxt = NULL;
    } else {
        criware_eu_803878BC(adxt, NULL);
        ADXT_SetAutoRcvr(adxt, 0);
    }
    if (adxt == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C04);
    }
    ADXT_EntryFltFunc(adxt, criware_803BD518, self);
    sj = SJRBF_Create(inf->para.buf, inf->para.bufSiz, inf->para.extSiz);
    if (sj == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C05);
    }
    inf->sj = sj;
    inf->adxt = adxt;

    ao = &self->aoapIf;
    self->trn[7].hdr = ao;
    ao->rna = adxt->rna;
    ao->setOutPan = SFADXT_SetOutPan;
    ao->getOutPan = SFADXT_GetOutPan;
    ao->setOutVol = SFADXT_SetOutVol;
    ao->getOutVol = SFADXT_GetOutVol;
    ao->setSpeed = SFADXT_SetSpeed;

    ADXT_StartSj(adxt, sj);
    sfadxt_WaitStart(self);
    SFTIM_SetTimeFn(self, sfadxt_GetTime, 2);
    SFSET_SetCond(self, 0xf, 2);
    return 0;
}

s32 sfadxt_InitInf(SfdHandle* self, SfdAdxtInf* inf) {
    SfdAdxtPara* para = &sfadxt_para;
    SfdTst* tst;
    SfdTime64 tolerance;
    SfdTime64 excessErr;
    SfdTime64 adjStart;
    SfdTime64 adjPoff;

    if (para->buf == NULL || para->work == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C06);
    }
    tst = &self->tim.tst;
    inf->para = *para;
    inf->adxt = NULL;
    inf->sj = NULL;
    inf->time = -1;
    inf->timeUnit = 1;
    inf->waitStart = 0;
    inf->discardSmpl = 0;
    inf->field_0x34 = 0;
    inf->silenceSmpl = 0;
    inf->feed = sfadxt_CopyData;
    inf->field_0x40 = 0;
    inf->svrFreq = -1;
    inf->copyLen = 0;
    inf->field_0x4c = 0;

    /* the conditions are in microseconds */
    tolerance.count = SFSET_GetCond(self, 0x3f);
    tolerance.scale = 1000000;
    excessErr.count = SFSET_GetCond(self, 0x40);
    excessErr.scale = 1000000;
    adjStart.count = SFSET_GetCond(self, 0x41);
    adjStart.scale = 1000000;
    adjPoff.count = SFSET_GetCond(self, 0x42);
    adjPoff.scale = 1000000;
    SFTST_Create(tst);
    SFTST_SetTstFlg(tst, SFSET_GetCond(self, 0x48));
    SFTST_SetTolerance(tst, &tolerance);
    SFTST_SetExcessErr(tst, &excessErr);
    SFTST_SetAdjStart(tst, &adjStart);
    SFTST_SetAdjPoff(tst, &adjPoff);
    SFTST_SetMovaveRange(tst, SFSET_GetCond(self, 0x3e));
    SFTST_SetSpeed(tst, 1, 1);
    UTY_InitTmr(SFSET_GetCond(self, 0x3d));
    return 0;
}

s32 sfadxt_GetTime(SfdHandle* self, s32* time, s32* unit) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;
    SfdTst* tst = &self->tim.tst;

    if (SFTIM_ChkRegularTime(self, (int*)time, (int*)unit) == 0) {
        return 0;
    }
    if (self->errorState == 4) {
        SfdTime64 ot;
        SfdTime64 ht;
        SfdTime64 mt;
        s32 adxtUnit;
        s32 adxtTime;
        s32 outTime;
        s32 outUnit;

        sfadxt_stat = ADXT_GetStat(adxt);
        ADXT_GetTime(adxt, &adxtTime, &adxtUnit);
        mt.count = adxtTime;
        mt.scale = adxtUnit;
        ht.count = UTY_GetTmr();
        ht.scale = UTY_GetTmrUnit();
        SFTST_Calc(tst, &mt, &ht, &ot);
        outTime = ot.count;
        outUnit = ot.scale;
        if (w->time < outTime) {
            w->time = outTime;
            w->timeUnit = outUnit;
        }
    }
    *time = w->time;
    *unit = w->timeUnit;
    return 0;
}

static s32 sfadxt_DestroyAdxt(SfdHandle* self, ADXT_OBJ_* adxt) {
    SfdAdxtInf* w;

    if (SFPLY_GetResetFlg() != 1) {
        ADXT_Destroy(adxt);
        return 0;
    }
    /* keep the decoder for the player the reset creates */
    w = self->trn[3].hdr;
    ADXT_Stop(w->adxt);
    sSfdGlob.adxt = adxt;
    return 0;
}

s32 SFADXT_Destroy(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;
    SJ sj = w->sj;
    s32 ret;

    if (adxt == NULL) {
        return 0;
    }
    sfadxt_para = w->para;
    ret = sfadxt_DestroyAdxt(self, adxt);
    sj->vtbl->Destroy(sj);
    UTY_FinishTmr();
    return ret;
}

int SFADXT_RequestStop(void) {
    return 0;
}

s32 SFADXT_Start(SfdHandle* self) {
    ADXT_OBJ_* adxt;
    SfdAdxtInf* w = self->trn[3].hdr;
    SfdTst* tst = &self->tim.tst;

    adxt = w->adxt;
    w->waitStart = 0;
    if (self->field_0x005c != 1) {
        ADXT_Pause(adxt, 0);
        SFTST_Pause(tst, 0);
    }
    return 0;
}

s32 SFADXT_Stop(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;

    ADXT_Stop(w->adxt);
    return 0;
}

/* Plays on unless SFADXT_Start() was not called yet */
static void sfadxt_Resume(SfdHandle* self) {
    SfdTst* tst = &self->tim.tst;
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt;

    adxt = w->adxt;
    if (w->waitStart != 1) {
        ADXT_Pause(adxt, 0);
        SFTST_Pause(tst, 0);
    }
}

/* mode: 0 = play on, 1 = pause, 2 = step one frame */
s32 SFADXT_Pause(SfdHandle* self, s32* mode) {
    SfdAdxtInf* w = self->trn[3].hdr;
    ADXT_OBJ_* adxt = w->adxt;

    switch (*mode) {
    case 0:
        w->discardSmpl = 0;
        sfadxt_Resume(self);
        break;
    case 1:
        ADXT_Pause(adxt, 1);
        SFTST_Pause(&self->tim.tst, 1);
        break;
    case 2:
        if ((u32)ADXT_GetStat(adxt) > 1) {
            s32 sfreq = ADXT_GetSfreq(adxt);
            int unit;
            int time;
            s32 num;
            s32 total;
            SfdTime64 frame;

            SFTIM_GetTimeOneFrmVideo(self, &time, &unit);
            num = UTY_MulDiv(sfreq, time, unit);
            total = num + w->discardSmpl;
            /* keep whatever the decoder could not discard */
            w->discardSmpl = total - ADXT_DiscardSmpl(adxt, total);
            frame.count = num;
            frame.scale = sfreq;
            SFTST_GoNextFrame(&self->tim.tst, &frame);
        }
        break;
    }
    return 0;
}

s32 SFADXT_GetWrite(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000c03);
}

s32 SFADXT_AddWrite(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000c03);
}

s32 SFADXT_GetRead(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000c03);
}

s32 SFADXT_AddRead(SfdHandle* self) {
    return SFLIB_SetErr(self, 0xff000c03);
}

s32 SFADXT_Seek(SfdHandle* self) {
    SfdAdxtInf* w = self->trn[3].hdr;
    SfdAdxtSync* sync = sfadxt_GetSync(self);
    ADXT_OBJ_* adxt;

    if (sync == NULL) {
        return 0;
    }
    adxt = w->adxt;
    if (w->field_0x34 != 0) {
        return 0;
    }
    if (sync->seek == 0) {
        return 0;
    }
    sfadxt_seekfn(adxt, sync->numChan, sync->sfreq, sync->numSmpl);
    ADXT_SetTimeOfst(adxt, 0);
    w->field_0x34 = 1;
    w->feed = sfadxt_ExcludeSilence;
    return 0;
}

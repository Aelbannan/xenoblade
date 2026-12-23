// Auto-scaffolded catalog TU for CriWare/src/adx/adxt/adx_sjd
// Replace stubs with high-level C/C++ during decomp.

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_dcd.h"
#include "libs/CriWare/src/adx/adxt/adx_sjd.h"

s16* SJRBF_GetBufPtr(SJ sj);
s32 SJRBF_GetBufSize(SJ sj);
s32 SJRBF_GetXtrSize(SJ sj);

void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
void ADXERR_CallErrFunc2_(const char* msg, const char* detail);
void criware_eu_8038A864(ADXB* self);

/* The JP map names these. */
volatile s32 adxsjd_init_cnt = 0;
void (*adxsjd_svr_start_cb)(void* obj) = NULL;
void* adxsjd_svr_start_cb_obj = NULL;
void (*adxsjd_svr_end_cb)(void* obj) = NULL;
void* adxsjd_svr_end_cb_obj = NULL;
void (*pl2setsfreqfunc)(ADXB* adxb, s32 sfreq) = NULL;
ADXSJD adxsjd_obj[16] = {0};

/* Forward declarations */
void adxsjd_decode_prep(ADXSJD* self);
s16* adxsjd_get_wr(void* obj, s32* wpos, s32* nroom, s32* ntrap);
void adxsjd_decexec_end(ADXSJD* self);
void adxsjd_insert_proc(ADXSJD* self);
void adxsjd_discard_proc(ADXSJD* self);
void ADXSJD_ExecServer(void);

void ADXSJD_Init(void) {
    if (adxsjd_init_cnt == 0) {
        ADXB_Init();
        memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
    }
    adxsjd_init_cnt++;
}

void ADXSJD_Finish(void) {
    adxsjd_init_cnt--;
    if (adxsjd_init_cnt == 0) {
        memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
    }
}

ADXSJD* ADXSJD_Create(SJ inSj, s32 numChan, SJ* chan) {
    s16* bufPtr;
    SJ sj0;
    ADXSJD* sjd;
    s32 i;
    s32 j;
    s32 halfBuf;
    ADXB* adxb;

    /* Find a free slot in the 16-entry work area */
    sj0 = chan[0];
    for (i = 0; i < 16; i++) {
        if (adxsjd_obj[i].inUse == 0) break;
    }
    if (i == 16) return NULL;
    sjd = &adxsjd_obj[i];

    bufPtr = SJRBF_GetBufPtr(sj0);
    halfBuf = SJRBF_GetBufSize(sj0) / 2;
    sjd->adxb = ADXB_Create(numChan, bufPtr, halfBuf, halfBuf + SJRBF_GetXtrSize(sj0) / 2);
    adxb = sjd->adxb;
    if (adxb == NULL) return NULL;

    ADXB_EntryGetWrFunc(adxb, adxsjd_get_wr, sjd);
    sjd->inSj = inSj;
    sjd->numChan = numChan;

    for (j = 0; j < numChan; j++) {
        sjd->chan[j] = chan[j];
    }

    sjd->status = 0;
    sjd->hdrLen = 0;
    sjd->totalSmpl = 0;
    sjd->totalDtLen = 0;
    sjd->decPos = 0;
    sjd->maxDecSmpl = 0x7FFFFFFF;
    sjd->trapNumSmpl = -1;
    sjd->trapCnt = 0;
    sjd->trapDtLen = 0;
    sjd->ahxFlag = 0;
    sjd->insertCnt = 0;
    sjd->discardCnt = 0;
    sjd->trapFunc = NULL;
    sjd->trapObj = NULL;
    sjd->dataCb = NULL;
    sjd->dataCbObj = NULL;
    sjd->inUse = 1;

    return sjd;
}

void ADXSJD_Destroy(ADXSJD* self) {
    ADXB* adxb;
    if (self == NULL) return;

    adxb = self->adxb;
    if (adxb != NULL) {
        self->adxb = NULL;
        ADXB_Destroy(adxb);
    }

    ADXCRS_Lock();
    memset(self, 0, sizeof(*self));
    ADXCRS_Unlock();
}

s32 ADXSJD_GetStat(ADXSJD* self) {
    return self->status;
}

void ADXSJD_SetInSj(ADXSJD* self, SJ sj) {
    self->inSj = sj;
    ADXB_SetAhxInSj(self->adxb, sj);
}

void ADXSJD_SetMaxDecSmpl(ADXSJD* self, s32 val) {
    self->maxDecSmpl = val;
    ADXB_SetAhxDecSmpl(self->adxb, val);
}

void ADXSJD_TermSupply(ADXSJD* self) {
    ADXB_AhxTermSupply(self->adxb);
}

void ADXSJD_Start(ADXSJD* self) {
    self->hdrLen = 0;
    self->totalSmpl = 0;
    self->totalDtLen = 0;
    self->decPos = 0;
    self->maxDecSmpl = 0x7FFFFFFF;
    self->trapNumSmpl = -1;
    self->trapCnt = 0;
    self->trapDtLen = 0;
    self->ahxFlag = 0;
    self->insertCnt = 0;
    self->discardCnt = 0;
    self->status = 1;
}

void ADXSJD_Stop(ADXSJD* self) {
    ADXB_Stop(self->adxb);
    self->status = 0;
}

void adxsjd_decode_prep(ADXSJD* self) {
    ADXB* adxb = self->adxb;
    SJ inSj = self->inSj;
    struct {
        SJCK tail; /* sp+0x08: remainder chunk */
        SJCK head; /* sp+0x10: chunk consumed by the decoder */
    } chk;
    s32 hdrLen;
    s32 fmt;

    /* Read one chunk from the input SJ (vtable slot 6 takes a size limit) */
    inSj->vtbl->GetChunk(inSj, 1, 0xC800, &chk.head);

    /* Empty chunk: give it back */
    if (chk.head.len <= 0) {
        inSj->vtbl->UngetChunk(inSj, 1, &chk.head);
        return;
    }

    /* Fresh non-AHX stream: skip zero padding before the header */
    if (adxb->defFmt == 0 && adxb->fmt != 0x0D) {
        s8* p = (s8*)chk.head.data;
        s32 idx;
        /* Condition-first loop: idx starts at 0 so the body never runs
         * (matches retail, which guards with a constant-false test) */
        for (idx = 0; idx < 0; idx++) {
            if (*p != 0) break;
            p++;
        }
        SJ_SplitChunk(&chk.head, idx, &chk.tail, &chk.head);
        inSj->vtbl->PutChunk(inSj, 0, &chk.tail);
        if (chk.head.len < 0x10) {
            /* Too small to hold a header */
            inSj->vtbl->UngetChunk(inSj, 1, &chk.head);
            return;
        }
    }

    if (adxb->defFmt == 0 && adxb->fmt != 0x0D) {
        hdrLen = ADXB_DecodeHeader(adxb, chk.head.data, chk.head.len);
        if (hdrLen == 0 || hdrLen > chk.head.len) {
            inSj->vtbl->UngetChunk(inSj, 1, &chk.head);
            return;
        } else if (hdrLen < 0) {
            inSj->vtbl->UngetChunk(inSj, 1, &chk.head);
            /* NOTE: retail emits no argument setup here */
            if (ADXB_GetDecErrMode() == 0) {
                ADXERR_CallErrFunc2_("E03010901 ADXB_DecodeHeader: ", "Can not decode this file format.");
            }
            self->status = 4;
            return;
        }
    } else {
        if (adxb->fmt == 0x0D) {
            ADXB_SetDefPrm(adxb);
            hdrLen = 0;
        } else {
            criware_eu_8038A864(adxb);
            hdrLen = 0;
        }
    }

    self->hdrLen = hdrLen;

    /* Notify the registered filter callback with the stream properties */
    if (self->fltFunc != NULL) {
        s32 fltFmt = ADXB_GetFormat(adxb);
        s32 fltCh = ADXB_GetNumChan(adxb);
        s32 fltSfreq = ADXB_GetSfreq(adxb);
        s32 fltTotal = ADXB_GetTotalNumSmpl(adxb);
        self->fltFunc(self->fltObj, fltFmt, fltCh, fltSfreq, fltTotal);
    }

    /* AHX streams set a dedicated flag */
    if (ADXB_GetFormat(adxb) == 4) {
        self->ahxFlag = 1;
    }

    /* Format 2 carries inline SPSD info right after the header */
    if (ADXB_GetFormat(adxb) == 2) {
        memcpy(&self->spsd[0], chk.head.data,
               (chk.head.len < 0x40) ? chk.head.len : 0x40);
    }

    fmt = ADXB_GetFormat(adxb);
    if ((u32)(fmt - 0xA) <= 3 || fmt == 0x14 || fmt == 0xF) {
        /* These formats re-read everything themselves */
        inSj->vtbl->UngetChunk(inSj, 1, &chk.head);
    } else {
        /* Consume the header, queue the remainder for decoding */
        SJ_SplitChunk(&chk.head, hdrLen, &chk.head, &chk.tail);
        inSj->vtbl->PutChunk(inSj, 0, &chk.head);
        inSj->vtbl->UngetChunk(inSj, 1, &chk.tail);
    }

    /* The Pro Logic II encoder wants to know the sampling rate */
    if (adxb->pl2 != NULL) {
        if (pl2setsfreqfunc != NULL) {
            pl2setsfreqfunc(adxb, adxb->sfreq);
        }
    }

    self->status = 2;
}

s16* adxsjd_get_wr(void* obj, s32* wpos, s32* nroom, s32* ntrap) {
    ADXSJD* self = obj;
    SJ sj = self->chan[0];
    s32 i;

    for (i = 0; i < ADXB_GetNumChan(self->adxb); i++) {
        self->chan[i]->vtbl->GetChunk(self->chan[i], SJ_FREE, 0x4000, &self->chanChunk[i]);
    }

    *wpos = (self->chanChunk[0].data - (u8*)SJRBF_GetBufPtr(sj)) / 2;
    *nroom = (self->chanChunk[0].len / 2 < self->maxDecSmpl) ? self->chanChunk[0].len / 2 : self->maxDecSmpl;
    if (self->trapNumSmpl >= 0) {
        *ntrap = self->trapNumSmpl - self->trapCnt;
    } else {
        *ntrap = 0x1FFFFFFF;
    }

    return ADXB_GetPcmBuf(self->adxb);
}

void adxsjd_decexec_start(ADXSJD* sjd) {
    ADXB* adxb = sjd->adxb;
    SJ inSj = sjd->inSj;
    s32 flg = 0; /* end-of-stream flag; also holds the read-limit constant */
    SJCK tail;   /* sp+0x18: remainder chunk given back to the input SJ */
    SJCK mid;    /* sp+0x10: scratch chunk for the PCM truncation split */
    s16 footerLen;  /* sp+0x08 */
    s32 totalSmpl;

    /* Trap callback: fires once the decoded-sample counter reaches the trap point */
    {
        s32 trapNum = sjd->trapNumSmpl;
        if (trapNum >= 0 && sjd->trapCnt >= trapNum) {
            if (sjd->trapFunc != NULL) {
                sjd->trapFunc(sjd->trapObj);
            }
        }
    }

    /* AHX stream: stop once its dedicated server drained the input */
    if (sjd->ahxFlag == 1) {
        if (inSj->vtbl->GetNumData(inSj, 1) == 0) {
            sjd->status = 3;
            return;
        }
    }

    /* Pull the next chunk into the handle's persistent chunk */
    inSj->vtbl->GetChunk(inSj, 1, 0x7FFFFFFF,
                                                            &sjd->chunk);

    /* Format not yet determined: sniff for an AHX footer tag */
    if (ADXB_GetFormat(adxb) == 0) {
        if (sjd->chunk.len >= 4) {
            if (*(u16*)sjd->chunk.data == 0x8001) {
                sjd->status = 3;
                if (ADX_DecodeFooter(sjd->chunk.data, sjd->chunk.len, &footerLen) == 0) {
                    if ((s32)footerLen > sjd->chunk.len) {
                        /* Not enough data for the footer yet: give the chunk back */
                        inSj->vtbl->UngetChunk(inSj, 1, &sjd->chunk);
                        return;
                    }
                    /* Consume the footer, queue the rest for decoding */
                    SJ_SplitChunk(&sjd->chunk, footerLen, &sjd->chunk, &tail);
                    inSj->vtbl->PutChunk(inSj, 0, &sjd->chunk);
                    inSj->vtbl->UngetChunk(inSj, 1, &tail);
                }

                /* Link switch: drain leading zero padding between linked streams */
                if (sjd->lnkSw != 0) {
                    u32 dataLen;
                    s32 skip;

                    flg = (s32)0x80000000; /* read-limit constant */
                    do {
                        inSj->vtbl->GetChunk(
                            inSj, 1, (u32)flg - 1, &sjd->chunk);
                        dataLen = sjd->chunk.len;
                        if (dataLen == 0) break;
                        for (skip = 0; skip < (s32)dataLen; skip++) {
                            if (((s8*)sjd->chunk.data)[skip] != 0) break;
                        }
                        SJ_SplitChunk(&sjd->chunk, skip, &sjd->chunk, &tail);
                        inSj->vtbl->PutChunk(inSj, 0, &sjd->chunk);
                        inSj->vtbl->UngetChunk(inSj, 1, &tail);
                    } while (skip >= (s32)dataLen);
                }
                return;
            }
        }
    }

    /* End-of-stream detection */
    totalSmpl = ADXB_GetTotalNumSmpl(sjd->adxb);
    if (sjd->decPos >= totalSmpl) {
        /* Looping PCM streams never end here */
        if (ADXB_GetFormat(adxb) != 1 || sjd->pcmLoop != 1) {
            flg = 1;
        }
    } else if (ADXB_GetFormat(adxb) == 0xA) {
        /* AHX: end shortly after the last block is consumed */
        s32 decPos = sjd->decPos;
        if (decPos > 0) {
            if (decPos + 0x240 >= totalSmpl) {
                flg = 1;
            }
        }
        if (totalSmpl <= 0) {
            flg = 1;
        }
    }

    if (flg != 0) {
        sjd->status = 3;
        inSj->vtbl->UngetChunk(inSj, 1, &sjd->chunk);
        return;
    }

    /* Wait until channel 0 has room for a whole block of samples */
    {
        u32 blkSmpl = ADXB_GetBlkSmpl(sjd->adxb);
        SJ sj0 = sjd->chan[0];
        s32 freeSize = sj0->vtbl->GetNumData(sj0, 0);
        s32 avail = freeSize / 2;
        if (avail < (s32)blkSmpl) {
            inSj->vtbl->UngetChunk(inSj, 1, &sjd->chunk);
            return;
        }
    }

    /* Non-looping 16-bit PCM: trim the final partial block */
    if (sjd->pcmLoop != 1 && ADXB_GetFormat(adxb) == 1) {
        if (ADXB_GetFmtBps(adxb) == 0x10) {
            s32 nch = ADXB_GetNumChan(sjd->adxb);
            s32 half = (sjd->chunk.len / nch) / 2;
            s32 decPos = sjd->decPos;
            if (decPos + half > totalSmpl) {
                s32 remain = totalSmpl - decPos;
                u32 byteLen = nch * remain * 2;
                SJ_SplitChunk(&sjd->chunk, byteLen, &sjd->chunk, &mid);
                inSj->vtbl->UngetChunk(inSj, 1, &mid);
            }
        } else {
            ADXERR_CallErrFunc2_("E07021901 adxsjd_decexec_start: ", "8 or 4bit WAV file can't playback continuously.");
        }
    }

    /* AHX: the decoder re-reads everything itself, give the chunk back */
    if (ADXB_GetFormat(adxb) == 0xA) {
        inSj->vtbl->UngetChunk(inSj, 1, &sjd->chunk);
    }

    ADXB_EntryData(adxb, sjd->chunk.data, sjd->chunk.len);
    ADXB_Start(adxb);
}

void adxsjd_decexec_end(ADXSJD* self) {
    ADXB* adxb;
    s32 totalSmpl;
    s32 decDtLen;
    s32 decNumSmpl;
    s32 i;
    SJ inSj;
    SJCK headChunk;
    SJCK tailChunk;

    inSj = self->inSj;
    adxb = self->adxb;
    totalSmpl = ADXB_GetTotalNumSmpl(adxb);
    decDtLen = ADXB_GetDecDtLen(adxb);
    decNumSmpl = ADXB_GetDecNumSmpl(adxb);

    /* Limit decoded samples unless looping PCM playback */
    if (ADXB_GetFormat(adxb) != ADXB_FMT_WAV || self->pcmLoop != 1) {
        decNumSmpl = (decNumSmpl < totalSmpl - self->decPos) ? decNumSmpl : totalSmpl - self->decPos;
    }

    SJ_SplitChunk(&self->chunk, decDtLen, &headChunk, &tailChunk);
    inSj->vtbl->PutChunk(inSj, SJ_FREE, &headChunk);
    inSj->vtbl->UngetChunk(inSj, SJ_DATA, &tailChunk);

    /* Per channel: split off the decoded samples, notify the callback, commit */
    for (i = 0; i < ADXB_GetNumChan(self->adxb); i++) {
        SJ_SplitChunk(&self->chanChunk[i], decNumSmpl * 2, &headChunk, &tailChunk);
        if (self->dataCb != NULL) {
            self->dataCb(self->dataCbObj, i, headChunk.data, headChunk.len);
        }
        self->chan[i]->vtbl->PutChunk(self->chan[i], SJ_DATA, &headChunk);
        self->chan[i]->vtbl->UngetChunk(self->chan[i], SJ_FREE, &tailChunk);
    }

    self->totalSmpl += decNumSmpl;
    self->totalDtLen += decDtLen;
    self->decPos += decNumSmpl;
    self->trapCnt += decNumSmpl;
    self->trapDtLen += decDtLen;
    ADXB_Reset(adxb);
}

static inline void adxsjd_exec_hndl(ADXSJD* sjd) {
    /* Insert proc: runs under the resource lock */
    if (sjd->insertCnt > 0) {
        ADXCRS_Lock();
        adxsjd_insert_proc(sjd);
        ADXCRS_Unlock();
    }

    /* State machine */
    if (sjd->status == 2) {
        u32 dtLen;
        ADXB* adxb = sjd->adxb;
        if (ADXB_GetStat(adxb) == 0) {
            adxsjd_decexec_start(sjd);
        }
        ADXB_ExecHndl(adxb);
        if (ADXB_GetStat(adxb) == 3) {
            adxsjd_decexec_end(sjd);
        }
        {
            /* Formats 0x0A-0x0C, 0x0F and 0x14 decode without decexec_end:
             * accumulate their block progress directly */
            s16 fmt = adxb->fmt;
            if ((u16)(fmt - 0x0A) <= 2 || fmt == 0x14 || fmt == 0x0F) {
                /* Re-read the handle: decexec_end may have rebound it */
                ADXB* adxb2 = sjd->adxb;
                u32 numSmpl;
                dtLen = ADXB_GetDecDtLen(adxb2);
                numSmpl = ADXB_GetDecNumSmpl(adxb2);
                sjd->totalSmpl += numSmpl;
                sjd->totalDtLen += dtLen;
                sjd->decPos += numSmpl;
            }
        }
    } else if (sjd->status == 1) {
        adxsjd_decode_prep(sjd);
    }

    /* Discard proc: runs under the resource lock */
    if (sjd->discardCnt > 0) {
        ADXCRS_Lock();
        adxsjd_discard_proc(sjd);
        ADXCRS_Unlock();
    }
}

void ADXSJD_ExecHndl(ADXSJD* sjd) {
    adxsjd_exec_hndl(sjd);
}

void adxsjd_insert_proc(ADXSJD* self) {
    SJCK ck;
    s32 i;
    s32 nbyte;
    s32 half;

    nbyte = self->insertCnt * 2;

    /* The smallest chunk any channel can take or give */
    for (i = 0; i < self->numChan; i++) {
        self->chan[i]->vtbl->GetChunk(self->chan[i], SJ_FREE, 0x7FFFFFFF, &ck);
        nbyte = (nbyte < ck.len) ? nbyte : ck.len;
        self->chan[i]->vtbl->UngetChunk(self->chan[i], SJ_FREE, &ck);
    }

    half = nbyte / 2;
    nbyte = half * 2;
    if (nbyte <= 0) return;

    for (i = 0; i < self->numChan; i++) {
        self->chan[i]->vtbl->GetChunk(self->chan[i], SJ_FREE, nbyte, &ck);
        memset(ck.data, 0, nbyte);
        self->chan[i]->vtbl->PutChunk(self->chan[i], SJ_DATA, &ck);
    }

    self->insertCnt -= half;
}

void adxsjd_discard_proc(ADXSJD* self) {
    SJCK ck;
    s32 i;
    s32 nbyte;
    s32 half;

    nbyte = self->discardCnt * 2;

    /* The smallest chunk any channel can take or give */
    for (i = 0; i < self->numChan; i++) {
        self->chan[i]->vtbl->GetChunk(self->chan[i], SJ_DATA, 0x7FFFFFFF, &ck);
        nbyte = (nbyte < ck.len) ? nbyte : ck.len;
        self->chan[i]->vtbl->UngetChunk(self->chan[i], SJ_DATA, &ck);
    }

    half = nbyte / 2;
    nbyte = half * 2;
    if (nbyte <= 0) return;

    for (i = 0; i < self->numChan; i++) {
        self->chan[i]->vtbl->GetChunk(self->chan[i], SJ_DATA, nbyte, &ck);
        self->chan[i]->vtbl->PutChunk(self->chan[i], SJ_FREE, &ck);
    }

    self->discardCnt -= half;
}

void ADXSJD_ExecServer(void) {
    s32 i;

    if (adxsjd_svr_start_cb != NULL) {
        adxsjd_svr_start_cb(adxsjd_svr_start_cb_obj);
    }

    for (i = 0; i < 16; i++) {
        if (adxsjd_obj[i].inUse == 1) {
            adxsjd_exec_hndl(&adxsjd_obj[i]);
        }
    }

    if (adxsjd_svr_end_cb != NULL) {
        adxsjd_svr_end_cb(adxsjd_svr_end_cb_obj);
    }
}

s32 ADXSJD_GetDecDtLen(ADXSJD* self) { return self->totalDtLen; }

s32 ADXSJD_GetDecNumSmpl(ADXSJD* self) { return self->totalSmpl; }

void ADXSJD_SetDecPos(ADXSJD* self, s32 val) { self->decPos = val; }

void ADXSJD_SetLnkSw(ADXSJD* self, s32 val) {
    self->lnkSw = val;
    ADXB_SetLnkSw(self->adxb, val);
}

void ADXSJD_SetDefFmt(ADXSJD* self, void* fmt) {
    ADXB_SetDefFmt(self->adxb, fmt);
}

void ADXSJD_EntryFltFunc(ADXSJD* self, ADXSJD_FLTFUNC func, void* obj) {
    self->fltFunc = func;
    self->fltObj = obj;
}

void ADXSJD_EntryTrapFunc(ADXSJD* self, ADXSJD_TRAPFUNC func, void* obj) {
    self->trapFunc = func;
    self->trapObj = obj;
}

void ADXSJD_SetTrapNumSmpl(ADXSJD* self, s32 val) { self->trapNumSmpl = val; }

void ADXSJD_SetTrapCnt(ADXSJD* self, s32 val) { self->trapCnt = val; }

void ADXSJD_SetTrapDtLen(ADXSJD* self, s32 val) { self->trapDtLen = val; }

s32 ADXSJD_GetFormat(ADXSJD* self) {
    return ADXB_GetFormat(self->adxb);
}

s32 ADXSJD_GetSfreq(ADXSJD* self) {
    return ADXB_GetSfreq(self->adxb);
}

s32 ADXSJD_GetNumChan(ADXSJD* self) {
    return ADXB_GetNumChan(self->adxb);
}

s32 ADXSJD_GetOutBps(ADXSJD* self) {
    return ADXB_GetOutBps(self->adxb);
}

s32 ADXSJD_GetBlkSmpl(ADXSJD* self) {
    return ADXB_GetBlkSmpl(self->adxb);
}

s32 ADXSJD_GetTotalNumSmpl(ADXSJD* self) {
    return ADXB_GetTotalNumSmpl(self->adxb);
}

s32 ADXSJD_GetNumLoop(ADXSJD* self) {
    return ADXB_GetNumLoop(self->adxb);
}

s32 ADXSJD_GetLpStartPos(ADXSJD* self) {
    return ADXB_GetLpStartPos(self->adxb);
}

s32 ADXSJD_GetLpStartOfst(ADXSJD* self) {
    if (self == NULL) return 0;
    return ADXB_GetLpStartOfst(self->adxb);
}

s32 ADXSJD_GetLpEndPos(ADXSJD* self) {
    return ADXB_GetLpEndPos(self->adxb);
}

s32 ADXSJD_GetLpEndOfst(ADXSJD* self) {
    return ADXB_GetLpEndOfst(self->adxb);
}

s16 ADXSJD_GetDefOutVol(ADXSJD* self) {
    if (ADXB_GetAinfLen(self->adxb) > 0) {
        if (self->status == 2 || self->status == 3) {
            return ADXB_GetDefOutVol(self->adxb);
        }
    }
    return 0;
}

s16 ADXSJD_GetDefPan(ADXSJD* self, s32 pan) {
    if (ADXB_GetAinfLen(self->adxb) > 0) {
        if (self->status == 2 || self->status == 3) {
            return ADXB_GetDefPan(self->adxb, pan);
        }
    }
    return -128;
}

u8* ADXSJD_GetSpsdInfo(ADXSJD* self) { return self->spsd; }

void ADXSJD_TakeSnapshot(ADXSJD* self) {
    ADXB_TakeSnapshot(self->adxb);
}

void ADXSJD_RestoreSnapshot(ADXSJD* self) {
    ADXB_RestoreSnapshot(self->adxb);
}

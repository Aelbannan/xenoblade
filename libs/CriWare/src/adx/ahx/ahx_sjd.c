// AHX SJD (Streaming Jingle Decoder)
// libs/CriWare/src/adx/ahx/ahx_sjd.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/ahx/ahx_sjd.h"
#include "libs/CriWare/src/adx/ahx/ahx_ftbl.h"
#include "libs/CriWare/src/adx/ahx/ahx_wtbl.h"

/* Sizes the decoder checks the work area against */
#define AHXBSR_WORK_SIZE 0x34
#define AHXDCD_WORK_SIZE 0x1BF0

// CRI build-banner idiom: AHXSJD_Init touches the banner pointer so the linker keeps it.
extern const char* const volatile ahxsjd_build;  // volatile-ok: CRI *_build banner pointer; dead reads are retail (0xac), plain form DCEs them (0xa0)
s32 ahxsjd_init_cnt;

void AHXSJD_Init(void) {
    f32* tbl;
    s32 size;

    ahxsjd_build;
    ahxsjd_build;

    if (ahxsjd_init_cnt == 0) {
        /* one pointer serves all four tables in retail */
        AHXTBL_GetAtblInfo((ATblEntry**)&tbl, &size);
        AHXSJD_SetupAtbl((ATblEntry*)tbl, size);
        AHXTBL_GetMtblInfo(&tbl, &size);
        AHXSJD_SetupMtbl(tbl, size);
        AHXTBL_GetFtblInfo(&tbl, &size);
        AHXSJD_SetupFtbl(tbl, size);
        AHXTBL_GetWtblInfo(&tbl, &size);
        AHXSJD_SetupWtbl(tbl, size);
        AHXDCD_Init();
    }
    ahxsjd_init_cnt++;
}

void AHXSJD_Finish(void) {
    if (ahxsjd_init_cnt == 1) {
        AHXDCD_Finish();
    }
    ahxsjd_init_cnt--;
}

static void ahxsjd_ResetCnt(AHXSJD* sjd) {
    sjd->termSupply = 0;
    sjd->field_0x1c = 0;
    sjd->decTotal = 0;
    sjd->decDtLen = 0;
    sjd->decNumSmpl = 0;
    sjd->lnkNumSmpl = 0;
    sjd->field_0x30 = 0;
    sjd->maxDecSmpl = 0x7FFFFFFF;
    sjd->trapNumSmpl = -1;
    sjd->trapCnt = 0;
    sjd->field_0x44 = 0;
}

AHXSJD* AHXSJD_Create(SJ inSj, s32 numChan, SJ* outSj, void* work, s32 workSize) {
    AHXSJD* sjd;
    u8* bsrWork;
    u8* dcdWork;
    u8* end = (u8*)work + workSize;
    s32 i;

    sjd = (AHXSJD*)ROUND_UP_PTR(work, 8);
    memset(sjd, 0, sizeof(AHXSJD));

    /* the bit reader and the decoder live behind the handle */
    bsrWork = (u8*)ROUND_UP_PTR(sjd + 1, 8);
    dcdWork = bsrWork + AHXBSR_WORK_SIZE;
    if (dcdWork > end) return NULL;
    sjd->bsr = AHXBSR_Create(inSj, bsrWork, AHXBSR_WORK_SIZE);
    if (sjd->bsr == NULL) return NULL;

    dcdWork = (u8*)ROUND_UP_PTR(dcdWork, 8);
    if (dcdWork + AHXDCD_WORK_SIZE > end) {
        AHXBSR_Destroy(sjd->bsr);
        return NULL;
    }
    sjd->dcd = AHXDCD_Create(dcdWork, AHXDCD_WORK_SIZE);
    if (sjd->dcd == NULL) {
        AHXBSR_Destroy(sjd->bsr);
        return NULL;
    }

    sjd->numChan = numChan;
    sjd->inSj = inSj;
    for (i = 0; i < numChan; i++) {
        sjd->outSj[i] = outSj[i];
    }
    sjd->stat = 0;
    ahxsjd_ResetCnt(sjd);
    sjd->trapFunc = NULL;
    sjd->trapObj = NULL;
    sjd->fltFunc = NULL;
    sjd->fltObj = NULL;
    sjd->used = 1;
    return sjd;
}

void AHXSJD_Destroy(AHXSJD* sjd) {
    if (sjd == NULL) return;
    if (sjd->bsr != NULL) {
        AHXBSR* bsr = sjd->bsr;
        sjd->bsr = NULL;
        AHXBSR_Destroy(bsr);
    }
    if (sjd->dcd != NULL) {
        AHXDCD* dcd = sjd->dcd;
        sjd->dcd = NULL;
        AHXDCD_Destroy(dcd);
    }
    memset(sjd, 0, sizeof(AHXSJD));
}

s32 AHXSJD_GetStat(AHXSJD* sjd) { return sjd->stat; }

void AHXSJD_SetInSj(AHXSJD* sjd, SJ sj) { sjd->inSj = sj; }

void AHXSJD_Start(AHXSJD* sjd) {
    ahxsjd_ResetCnt(sjd);
    AHXBSR_Restruct(sjd->bsr, sjd->inSj);
    AHXDCD_SetBsr(sjd->dcd, sjd->bsr);
    sjd->stat = 1;
}

void AHXSJD_Stop(AHXSJD* sjd) {
    AHXDCD_Reset(sjd->dcd);
    sjd->stat = 0;
}

/* Decodes one frame into the output joint */
void criware_8038CB9C(AHXSJD* sjd) {
    s32 total;
    s32 outSmpl;
    AHXDCD* dcd;
    s32 bps;
    s32 decoded;
    s32 num;
    s32 nbyte;
    SJCK ck;
    SJCK rest;

    dcd = sjd->dcd;
    outSmpl = AHXDCD_GetOutSmpl(dcd);
    bps = AHXDCD_GetOutBps(sjd->dcd) / 8;
    if (sjd->outSj[0]->vtbl->GetNumData(sjd->outSj[0], SJ_FREE) / bps < outSmpl) return;

    if (AHXDCD_IsEof(dcd)) {
        s32 ret = AHXDCD_DecodeFrmHdr(dcd);

        if (ret == 1) {
            if (sjd->lnkSw == 0) {
                sjd->stat = 3;
                return;
            }
            sjd->lnkNumSmpl += sjd->decNumSmpl;
            sjd->decTotal = 0;
            sjd->decNumSmpl = 0;
            return;
        }
        if (ret == -1) return;
    }

    sjd->outSj[0]->vtbl->GetChunk(sjd->outSj[0], SJ_FREE, outSmpl * bps, &ck);
    if (outSmpl != ck.len / bps) {
        sjd->outSj[0]->vtbl->UngetChunk(sjd->outSj[0], SJ_FREE, &ck);
        return;
    }
    decoded = AHXDCD_DecodeData(dcd, (s16*)ck.data, 0, outSmpl);

    /* the first 480 samples are the delay of the filter bank */
    num = (sjd->decTotal < 480) ? 0 : decoded;
    total = AHXDCD_GetTotalNumSmpl(sjd->dcd);
    if (num + sjd->decNumSmpl > total) num = total - sjd->decNumSmpl;

    nbyte = num * bps;
    rest.len = ck.len;
    if (ck.len > nbyte) ck.len = nbyte;
    rest.len -= ck.len;
    if (rest.len == 0) {
        rest.data = NULL;
    } else {
        rest.data = ck.data + ck.len;
    }

    if (sjd->fltFunc != NULL && num > 0) sjd->fltFunc(sjd->fltObj, 0, ck.data, ck.len);
    sjd->outSj[0]->vtbl->PutChunk(sjd->outSj[0], SJ_DATA, &ck);
    sjd->outSj[0]->vtbl->UngetChunk(sjd->outSj[0], SJ_FREE, &rest);

    sjd->decTotal += decoded;
    sjd->decDtLen = (AHXBSR_Tell(sjd->bsr) + 7) / 8;
    sjd->decNumSmpl += num;
    sjd->field_0x30 += decoded;
    sjd->trapCnt += decoded;
    if (sjd->trapNumSmpl >= 0 && sjd->trapCnt >= sjd->trapNumSmpl) {
        if (sjd->trapFunc != NULL) sjd->trapFunc(sjd->trapObj);
    }
    if (sjd->lnkSw == 0 && sjd->decNumSmpl >= total) sjd->stat = 3;
}

void AHXSJD_ExecHndl(AHXSJD* sjd) {
    if (sjd->stat == 2) {
        criware_8038CB9C(sjd);
    } else if (sjd->stat == 1) {
        if (sjd->inSj->vtbl->GetNumData(sjd->inSj, SJ_DATA) >= 0x24) {
            AHXDCD_DecodeHeader(sjd->dcd);
            AHXDCD_DecodeFrmHdr(sjd->dcd);
            sjd->stat = 2;
        }
    }
}

s32 AHXSJD_GetDecDtLen(AHXSJD* sjd) { return sjd->decDtLen; }

s32 AHXSJD_GetDecNumSmpl(AHXSJD* sjd) { return sjd->lnkNumSmpl + sjd->decNumSmpl; }

void AHXSJD_EntryFltFunc(AHXSJD* sjd, AHXSJD_FLTFUNC func, void* obj) {
    sjd->fltFunc = func;
    sjd->fltObj = obj;
}

void AHXSJD_SetExtPrm(AHXSJD* sjd, s16* key) { AHXDCD_SetExtPrm(sjd->dcd, key); }

void AHXSJD_SetDecSmpl(AHXSJD* sjd, s32 nsmpl) { sjd->maxDecSmpl = nsmpl; }

void AHXSJD_TermSupply(AHXSJD* sjd) { sjd->termSupply = 1; }

void AHXSJD_SetLnkSw(AHXSJD* sjd, s32 sw) {
    if (sw == 0) {
        sjd->lnkSw = 0;
    } else {
        sjd->lnkSw = 1;
    }
}

/* Retail build banner (JP: anonymous string + ahxsjd_build pointer). */
const char ahxsjd_version_string[0x30] = "\nAHX/WII Ver.1.90 Build:Oct 28 2009 21:11:22\n";

const char* const volatile ahxsjd_build = ahxsjd_version_string;  // volatile-ok: CRI *_build banner pointer (see AHXSJD_Init)

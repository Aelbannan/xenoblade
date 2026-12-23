// ADXT library: playing files.
// libs/CriWare/src/adx/adxt/adx_tlk2.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxf/adxf.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"

char* CRICRW_Strcpy(char* dst, s32 size, const char* src);

#define ADXT_FNAME_LEN 0x100
#define ADXT_NSCT_ALL 0xFFFFF    /* up to the end of the file */

void ADXT_StartAfs(ADXT* adxt, s32 ptid, s32 flid) {
    ADXCRS_Enter();
    adxt_StartAfs(adxt, ptid, flid);
    ADXCRS_Leave();
}

void adxt_StartAfs(ADXT* adxt, s32 ptid, s32 flid) {
    char buf[16];
    s32 ofst;
    s32 nsct;
    void* dir;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1_("E02080811 adxt_StartAfs: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    if (ADXF_GetFnameRangeEx(ptid, flid, adxt->fnameBuf, &dir, &ofst, &nsct) != 0) return;
    if (adxt->stm == NULL) {
        ADXERR_ItoA2(ptid, flid, buf, 16);
        ADXERR_CallErrFunc2_("E8101202 adxt_StartAfs: can't open ", buf);
        adxt->errCode = -1;
        adxt->stat = ADXT_STAT_ERROR;
        return;
    }
    adxt->fname = adxt->fnameBuf;
    adxt->dir = dir;
    adxt->ofst = ofst;
    adxt->nsct = nsct;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->stmReq = 1;
    adxt->mode = ADXT_MODE_AFS;
    ADXT_SetLnkSw(adxt, 0);
}

void adxt_StartFnameRange(ADXT* adxt, const char* fname, void* dir, s32 ofst, s32 nsct) {
    if (adxt == NULL || fname == NULL) {
        ADXERR_CallErrFunc1_("E02080807 adxt_StartFnameRange: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    CRICRW_Strcpy(adxt->fnameBuf, ADXT_FNAME_LEN, fname);
    adxt->fname = adxt->fnameBuf;
    adxt->dir = dir;
    adxt->ofst = ofst;
    adxt->nsct = nsct;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->stmReq = 1;
    adxt->mode = ADXT_MODE_FNAME;
    ADXT_SetLnkSw(adxt, 0);
}

/* The whole file, in spite of the name */
void ADXT_StartFnameRange(ADXT* adxt, const char* fname) {
    ADXCRS_Enter();
    adxt_StartFnameRange(adxt, fname, NULL, 0, ADXT_NSCT_ALL);
    ADXCRS_Leave();
}

/* Dropped by the linker: only the names in the error texts are known, the
 * bodies are guesses. */
void adxt_StartMem2(ADXT* adxt, void* data, s32 size) {
    SJ sj;

    if (adxt == NULL || data == NULL) {
        ADXERR_CallErrFunc1_("E02080809 adxt_StartMem2: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    sj = SJMEM_Create(data, size);
    if (sj == NULL) {
        ADXERR_CallErrFunc1_("E8101207: can't create sj (adxt_StartMem)");
        return;
    }
    adxt->mode = ADXT_MODE_MEM;
    adxt_start_sj(adxt, sj);
}

void adxt_StartMemIdx(ADXT* adxt, void* acx, s32 no) {
    SJ sj;

    if (adxt == NULL || acx == NULL) {
        ADXERR_CallErrFunc1_("E02080810 adxt_StartMemIdx: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    sj = SJMEM_Create(acx, no);
    if (sj == NULL) {
        ADXERR_CallErrFunc1_("E8101207: can't create sj (adxt_StartMemIdx)");
        return;
    }
    adxt->mode = ADXT_MODE_MEM;
    adxt_start_sj(adxt, sj);
}

// AHX link: ADXT AHX streaming attach/detach and per-frame execution.
// libs/CriWare/src/adx/ahx/ahx_link.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"
#include "libs/CriWare/src/adx/ahx/ahx_sjd.h"

// AHX link callbacks registered by ADXT_AttachAhx.
extern void (*adxb_ahx_exec_one)(ADXB*);           /* exec one */
extern void (*adxb_ahx_term_supply)(AHXSJD*);         /* term supply */
extern void (*adxb_ahx_dec_smpl)(AHXSJD*, s32);    /* set dec sample */
extern void (*adxb_ahx_in_sj)(AHXSJD*, SJ); /* set input sj */

void ADXM_Lock(void);
void ADXM_Unlock(void);

void AHXLINK_DetachAhx(ADXT* handle);
void AHXLINK_ExecOneAhx(ADXB* handle);
void AHXLINK_TermSupply(AHXSJD* sjd);
void AHXLINK_SetDecSmpl(AHXSJD* sjd, s32 val);

void ADXT_AttachAhx(ADXT* adxt, void* work, s32 workSize) {
    ADXSJD* info;
    ADXB* ahx;
    AHXSJD* sjd;

    if (adxt == NULL || work == NULL) {
        ADXERR_CallErrFunc1_("E2005092203 : NULL pointer is passed.");
        return;
    }
    if (workSize < 0x2000) {
        ADXERR_CallErrFunc1_("E2005092204 : Work area size is too short.");
        return;
    }

    ADXT_Stop(adxt);
    if (ahxdetachfunc != NULL) {
        ahxdetachfunc(adxt);
    }

    AHXSJD_Init();
    info = adxt->sjd;
    ahx = info->adxb;
    sjd = AHXSJD_Create(adxt->stmSj, 1, adxt->outSj, work, workSize);
    if (sjd == NULL) {
        ADXERR_CallErrFunc1_("E2005092202 : AHXSJD_Create function failed.");
        return;
    }

    ADXM_Lock();
    ahx->ahxsjd = sjd;
    ahxdetachfunc = AHXLINK_DetachAhx;
    adxb_ahx_exec_one = AHXLINK_ExecOneAhx;
    adxb_ahx_term_supply = AHXLINK_TermSupply;
    adxb_ahx_dec_smpl = AHXLINK_SetDecSmpl;
    adxb_ahx_in_sj = AHXSJD_SetInSj;
    ahxsetextfunc = AHXSJD_SetExtPrm;
    AHXSJD_EntryFltFunc(sjd, info->dataCb, info->dataCbObj);
    ADXM_Unlock();
}

// Forward the detach to the currently-registered AHX link detach callback.
void ADXT_DetachAhx(ADXT* adxt) {
    if (ahxdetachfunc != NULL) {
        ahxdetachfunc(adxt);
    }
}

void AHXLINK_DetachAhx(ADXT* handle) {
    ADXSJD* info;
    ADXB* ahx;
    AHXSJD* sjd;

    if (handle == NULL) {
        ADXERR_CallErrFunc1_("E2005092205 : NULL pointer is passed.");
        return;
    }

    ADXT_Stop(handle);
    info = handle->sjd;
    ahx = info->adxb;
    sjd = ahx->ahxsjd;

    if (sjd == NULL) return;

    ADXM_Lock();
    AHXSJD_Stop(sjd);
    AHXSJD_Destroy(sjd);
    ahx->ahxsjd = NULL;
    ADXM_Unlock();
    AHXSJD_Finish();
}

// Both register arguments are forwarded untouched via a bare tail branch
// (retail AHXLINK_SetDecSmpl has no frame).
void AHXLINK_SetDecSmpl(AHXSJD* sjd, s32 val) {
    AHXSJD_SetDecSmpl(sjd, val);
}

void AHXLINK_TermSupply(AHXSJD* sjd) {
    AHXSJD_TermSupply(sjd);
}

void AHXLINK_ExecOneAhx(ADXB* handle) {
    s32 i;
    AHXSJD* sjd;
    s32 stat;
    s32 delta;

    ADXM_Lock();
    sjd = handle->ahxsjd;

    stat = AHXSJD_GetStat(sjd);
    if (stat == 0) {
        handle->decNumSmpl = 0;
        handle->readSmpl = 0;
        AHXSJD_Stop(sjd);
    }

    if (handle->stat == 1) {
        if (handle->lnkSw == 0) {
            AHXSJD_SetLnkSw(sjd, 0);
        } else {
            AHXSJD_SetLnkSw(sjd, 1);
        }
        handle->readSmpl = 0;
        AHXSJD_Start(sjd);
        handle->stat = 2;
    } else if (handle->stat == 2) {
        for (i = 0; i < handle->ahxNumExec; i++) {
            AHXSJD_ExecHndl(sjd);
        }
        handle->decNumSmpl = AHXSJD_GetDecNumSmpl(sjd) - handle->readSmpl;
        delta = handle->decNumSmpl;
        handle->readSmpl = handle->readSmpl + delta;
        handle->decDtLen = AHXSJD_GetDecDtLen(sjd);
        stat = AHXSJD_GetStat(sjd);
        if (stat == 3) {
            AHXSJD_Stop(sjd);
            handle->stat = 0;
        }
    }

    ADXM_Unlock();
}



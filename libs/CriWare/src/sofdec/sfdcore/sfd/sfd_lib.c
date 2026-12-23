// SFD library: initialisation, error handling and trace records.
// libs/CriWare/src/sofdec/sfdcore/sfd/sfd_lib.c

#include <harness_catalog.h>
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_int.h"
#include "libs/CriWare/src/adx/svm/svm.h"
#include "libs/CriWare/src/adx/sj/sj.h"

/* svm.c, sj_rbf.c */

const char SFLIB_version_str[] = "\nCRI SFD/WII Ver.2.119 Build:Oct 28 2009 11:37:54\n\0Append: MW4302 WII30Jul2008Patch04\n";

/* Trace-record name strings (one object each, in first-use order). */
static const char sTrFunc_SFD_Init[] = "SFD_Init"; // name-guess
static const char sTrArg_vsync_mhz[] = "vsync_mhz"; // name-guess
static const char sTrArg_sfd_errcode[] = "sfd_errcode"; // name-guess
static const char sTrFunc_SFD_Create[] = "SFD_Create"; // name-guess
static const char sTrArg_cpara_members[] = "cpara_members"; // name-guess
static const char sTrArg_sfdhn[] = "sfdhn"; // name-guess
static const char sTrFunc_SFD_Destroy[] = "SFD_Destroy"; // name-guess
static const char sTrFunc_SFD_Start[] = "SFD_Start"; // name-guess
static const char sTrFunc_SFD_Stop[] = "SFD_Stop"; // name-guess
static const char sTrFunc_SFD_RequestStop[] = "SFD_RequestStop"; // name-guess
static const char sTrFunc_SFD_TermSupply[] = "SFD_TermSupply"; // name-guess
static const char sTrFunc_SFD_GetFrm[] = "SFD_GetFrm"; // name-guess
static const char sTrArg_frminf[] = "frminf"; // name-guess
static const char sTrArg_time[] = "time"; // name-guess
static const char sTrArg_ptype[] = "ptype"; // name-guess
static const char sTrFunc_SFD_RelFrm[] = "SFD_RelFrm"; // name-guess
static const char sTrFunc_SFD_ExecOne[] = "SFD_ExecOne"; // name-guess
static const char sTrFunc_SFLIB_SetErr[] = "SFLIB_SetErr"; // name-guess
static const char sTrFunc_SFMPS_ExecServer[] = "SFMPS_ExecServer"; // name-guess
static const char sTrArg_supplied[] = "supplied"; // name-guess
static const char sTrArg_consumed[] = "consumed"; // name-guess
static const char sTrArg_discarded[] = "discarded"; // name-guess
static const char sTrFunc_SFMPV_ExecServer[] = "SFMPV_ExecServer"; // name-guess
static const char sTrFunc_SFADXT_ExecServer[] = "SFADXT_ExecServer"; // name-guess
static const char sTrFunc_sfmpv_DecodePicAtr[] = "sfmpv_DecodePicAtr"; // name-guess
static const char sTrArg_mpvhn[] = "mpvhn"; // name-guess
static const char sTrArg_flowcnt[] = "flowcnt"; // name-guess
static const char sTrArg_rsiz[] = "rsiz"; // name-guess
static const char sTrArg_mpverr[] = "mpverr"; // name-guess
static const char sTrArg_sfderr[] = "sfderr"; // name-guess
static const char sTrFunc_sfmpv_DecodeFrm[] = "sfmpv_DecodeFrm"; // name-guess
static const char sTrArg_goporder[] = "goporder"; // name-guess
static const char sTrArg_disp_order_in_gop[] = "disp_order_in_gop"; // name-guess
static const char sTrArg_errcnt[] = "errcnt"; // name-guess
static const char sTrArg_rcvcnt[] = "rcvcnt"; // name-guess
static const char sTrArg_num_slices[] = "num_slices"; // name-guess
static const char sTrFunc_sfmpv_DecodePicAtr_ret[] = "sfmpv_DecodePicAtr_ret"; // name-guess
static const char sTrArg_dec_ttu_time[] = "dec_ttu.time"; // name-guess
static const char sTrFunc_sfply_AdjustPrepEnd[] = "sfply_AdjustPrepEnd"; // name-guess
static const char sTrArg_vplay[] = "vplay"; // name-guess
static const char sTrArg_aplay[] = "aplay"; // name-guess
static const char sTrArg_sync_mode[] = "sync_mode"; // name-guess
static const char sTrArg_etrg[] = "etrg"; // name-guess
static const char sTrFunc_sfd_isSkip[] = "sfd_isSkip"; // name-guess
static const char sTrArg_reason[] = "reason"; // name-guess
static const char sTrFunc_sfd_waitSupply[] = "sfd_waitSupply"; // name-guess
static const char sTrFunc_sfd_waitRelFrm[] = "sfd_waitRelFrm"; // name-guess
static const char sTrFunc_sfmpv_ConcatSub[] = "sfmpv_ConcatSub"; // name-guess
static const char sTrArg_concat_cnt[] = "concat_cnt"; // name-guess
static const char sTrArg_add_time[] = "add_time"; // name-guess
static const char sTrArg_concat_time[] = "concat_time"; // name-guess
static const char sTrArg_concat_framecount[] = "concat_framecount"; // name-guess
static const char sTrFunc_sftim_UpdateTime[] = "sftim_UpdateTime"; // name-guess
static const char sTrArg_vtime[] = "vtime"; // name-guess
static const char sTrArg_vtunit[] = "vtunit"; // name-guess

SfdTrcRec sTraceSfdInit = {
    sTrFunc_SFD_Init,
    { 0, 1, { { NULL, 0x4, sTrArg_vsync_mhz } } },
    { 0, 1, { { NULL, 0x5, sTrArg_sfd_errcode } } },
};

SfdTrcRec sTraceSfdCreate = {
    sTrFunc_SFD_Create,
    { 0, 1, { { NULL, 0xA, sTrArg_cpara_members } } },
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
};

SfdTrcRec sTraceSfdDestroy = {
    sTrFunc_SFD_Destroy,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdStart = {
    sTrFunc_SFD_Start,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdStop = {
    sTrFunc_SFD_Stop,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdRequestStop = {
    sTrFunc_SFD_RequestStop,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdTermSupply = {
    sTrFunc_SFD_TermSupply,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdGetFrm = {
    sTrFunc_SFD_GetFrm,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 3, { { NULL, 0xB, sTrArg_frminf }, { NULL, 0x4, sTrArg_time }, { NULL, 0x4, sTrArg_ptype } } },
};

SfdTrcRec sTraceSfdRelFrm = {
    sTrFunc_SFD_RelFrm,
    { 0, 2, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0xB, sTrArg_frminf } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfdExecOne = {
    sTrFunc_SFD_ExecOne,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 0 },
};

SfdTrcRec sTraceSflibSetErr = {
    sTrFunc_SFLIB_SetErr,
    { 0, 2, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0x5, sTrArg_sfd_errcode } } },
    { 0, 0 },
};

SfdTrcRec sTraceSfmpsExecServer = {
    sTrFunc_SFMPS_ExecServer,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 3, { { NULL, 0x6, sTrArg_supplied }, { NULL, 0x6, sTrArg_consumed }, { NULL, 0x6, sTrArg_discarded } } },
};

SfdTrcRec sTraceSfmpvExecServer = {
    sTrFunc_SFMPV_ExecServer,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 3, { { NULL, 0x6, sTrArg_supplied }, { NULL, 0x6, sTrArg_consumed }, { NULL, 0x6, sTrArg_discarded } } },
};

SfdTrcRec sTraceSfadxtExecServer = {
    sTrFunc_SFADXT_ExecServer,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
    { 0, 3, { { NULL, 0x6, sTrArg_supplied }, { NULL, 0x6, sTrArg_consumed }, { NULL, 0x6, sTrArg_discarded } } },
};

SfdTrcRec sTraceDecodePicAtr = {
    sTrFunc_sfmpv_DecodePicAtr,
    { 0, 2, { { NULL, 0xB, sTrArg_mpvhn }, { NULL, 0x4, sTrArg_flowcnt } } },
    { 0, 3, { { NULL, 0x4, sTrArg_rsiz }, { NULL, 0x4, sTrArg_mpverr }, { NULL, 0x4, sTrArg_sfderr } } },
};

SfdTrcRec sTraceDecodeFrm = {
    sTrFunc_sfmpv_DecodeFrm,
    { 0, 4, { { NULL, 0xB, sTrArg_mpvhn }, { NULL, 0x4, sTrArg_ptype }, { NULL, 0x4, sTrArg_goporder }, { NULL, 0x4, sTrArg_disp_order_in_gop } } },
    { 0, 4, { { NULL, 0x4, sTrArg_rsiz }, { NULL, 0x4, sTrArg_errcnt }, { NULL, 0x4, sTrArg_rcvcnt }, { NULL, 0x4, sTrArg_num_slices } } },
};

SfdTrcRecIn sTraceDecodePicAtrRet = {
    sTrFunc_sfmpv_DecodePicAtr_ret,
    { 0, 4, { { NULL, 0x4, sTrArg_ptype }, { NULL, 0x4, sTrArg_goporder }, { NULL, 0x4, sTrArg_disp_order_in_gop }, { NULL, 0x4, sTrArg_dec_ttu_time } } },
};

SfdTrcRecIn sTraceAdjustPrepEnd = {
    sTrFunc_sfply_AdjustPrepEnd,
    { 0, 5, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0x4, sTrArg_vplay }, { NULL, 0x4, sTrArg_aplay }, { NULL, 0x4, sTrArg_sync_mode }, { NULL, 0x4, sTrArg_etrg } } },
};

SfdTrcRecIn sTraceSfdIsSkip = {
    sTrFunc_sfd_isSkip,
    { 0, 2, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0xA, sTrArg_reason } } },
};

SfdTrcRecIn sTraceSfdWaitSupply = {
    sTrFunc_sfd_waitSupply,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
};

SfdTrcRecIn sTraceSfdWaitRelFrm = {
    sTrFunc_sfd_waitRelFrm,
    { 0, 1, { { NULL, 0xB, sTrArg_sfdhn } } },
};

SfdTrcRecIn sTraceSfmpvConcatSub = {
    sTrFunc_sfmpv_ConcatSub,
    { 0, 5, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0x4, sTrArg_concat_cnt }, { NULL, 0x4, sTrArg_add_time }, { NULL, 0x4, sTrArg_concat_time }, { NULL, 0x4, sTrArg_concat_framecount } } },
};

SfdTrcRecIn sSfdTimTraceData = {
    sTrFunc_sftim_UpdateTime,
    { 0, 3, { { NULL, 0xB, sTrArg_sfdhn }, { NULL, 0x4, sTrArg_vtime }, { NULL, 0x4, sTrArg_vtunit } } },
};

SfdErrInf sfd_lib_ctx_table = {0}; /* error callback used without a player */
SfdTraceCtx* gpSfdCoreTraceCb = NULL;
SfdSys SFLIB_libwork = {0};
s32 sflib_sizeof_sfdhn = 0;
static const char* cri_verstr_ptr = NULL;
SfdHandle* sfd_hn_last = NULL;

SfdErr fn_803C3400(SfdInitCfg* cfg);

s32 SFD_IsVersionCompatible(const char* ver, s32 hnSize) { return (hnSize == sizeof(SfdHandle)) ? 1 : 0; }

s32 SFD_Init(SfdInitCfg* cfg) {
    s32 err;

    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfdInit.entry.args[0].value = &cfg->vsyncRate;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdInit.entry);
    }
    sflib_sizeof_sfdhn = sizeof(SfdHandle);
    cri_verstr_ptr = SFLIB_version_str;
    UTY_InitTmr(1);
    SJRBF_Init();
    err = fn_803C3400(cfg);
    if (err == 0) {
        SFPLY_Init();
        SFHDS_Init();
        criware_803BFD20();
    }
    if (gpSfdCoreTraceCb != NULL) {
        sTraceSfdInit.exit.args[0].value = &err;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSfdInit.exit);
    }
    return err;
}

SfdErr fn_803C3400(SfdInitCfg* cfg) {
    SfdSys* sys = &SFLIB_libwork;
    SfdErr err;
    s32 field_0x00;
    s32 vsyncRate;

    UTY_MemsetDword(sys, 0, sizeof(*sys) / 4);
    MEM_Copy(sys->cond, SFPLY_cond_dfl, sizeof(sys->cond));
    field_0x00 = cfg->field_0x00;
    vsyncRate = cfg->vsyncRate;
    sys->field_0x190 = field_0x00;
    sys->field_0x194 = vsyncRate;
    sys->field_0x198 = 0;
    sys->field_0x1f8 = 0x5A5A5A5A;
    SFTIM_Init(&sys->tim, vsyncRate);
    SFBUF_Init(&sys->field_0x1b0);
    sys->field_0x1f0 = 0;
    sys->adxt = NULL;
    sys->hn[0] = NULL;
    sys->hn[1] = NULL;
    sys->hn[2] = NULL;
    sys->hn[3] = NULL;
    sys->hn[4] = NULL;
    sys->hn[5] = NULL;
    sys->hn[6] = NULL;
    sys->hn[7] = NULL;
    err = SFTRN_Init(sys->trn, cfg->field_0x00);
    if (err != 0) return err;
    return 0;
}

void fn_803C34DC(SfdErrInf* inf) {
    inf->fn = NULL;
    inf->obj = NULL;
    inf->code = 0;
    inf->field_0x0c = 0;
    inf->field_0x10 = 0;
}

s32 fn_803C34F8(SfdHandle* self, s32 err) { return SFLIB_SetErr(self, err); }

s32 SFLIB_SetErr(SfdHandle* self, s32 err) {
    if (err == 0) return 0;
    if (gpSfdCoreTraceCb != NULL) {
        sTraceSflibSetErr.entry.args[0].value = self;
        sTraceSflibSetErr.entry.args[1].value = &err;
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSflibSetErr.entry);
    }
    if (self == NULL) {
        s32 code = err;

        if (sfd_lib_ctx_table.code == 0) sfd_lib_ctx_table.code = code;
        if (code != 0) {
            SfdErrFn fn = sfd_lib_ctx_table.fn;

            if (fn != NULL) fn(sfd_lib_ctx_table.obj, code);
        }
    } else {
        s32 code = err;

        if (self->err.code == 0) self->err.code = code;
        if (code != 0) {
            SfdErrFn fn = self->err.fn;

            if (fn != NULL) fn(self->err.obj, code);
        }
        if (self->errorState > 0) {
            self->errorState = -self->errorState;
        }
    }
    if (gpSfdCoreTraceCb != NULL) {
        gpSfdCoreTraceCb->vtbl->trace(gpSfdCoreTraceCb, &sTraceSflibSetErr.exit);
    }
    return err;
}

s32 criware_803C0D94(SfdHandle* self, SfdErrFn fn, void* obj) {
    if (self == NULL) {
        sfd_lib_ctx_table.fn = fn;
        sfd_lib_ctx_table.obj = obj;
    } else {
        if (SFLIB_CheckHn(self) != 0) return SFLIB_SetErr(NULL, 0xFF000101);
        self->err.fn = fn;
        self->err.obj = obj;
    }
    return 0;
}

s32 SFLIB_CheckHn(SfdHandle* self) {
    if (self == NULL) return -1;
    if (self->errorState == 0) return -1;
    sfd_hn_last = self;
    return 0;
}

void SFLIB_LockCs(s32* cs) { SVM_Lock(); }

void SFLIB_UnlockCs(s32* cs) { SVM_Unlock(); }

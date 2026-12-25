// Library initialisation, error handling and trace records of the movie player.
// libs/CriWare/src/sofdec/mwply/mwsfdlib.c

#include <types.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/lsc/lsc.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

const struct {
    char build[0x30];
    char append[0x24];
} mwsfd_ver_str = {
    "\nMWSFD/WII Ver.4.95 Build:Oct 28 2009 21:13:31\n",
    "Append: MW4302 WII30Jul2008Patch04\n",
};

/* Transfer modules linked into the player. */
const SfdTrLst mwsfd_trentry = {{
    &SFD_tr_in_mem, &SFD_tr_sd_mps, &SFD_tr_vd_mpv, &SFD_tr_vo_manu,
    &SFD_tr_ad_adxt, &SFD_tr_ao_auto_p, &SFD_tr_uo,
}};
const SfdInitCfg mwsfd_initsfdpara = {(SfdTrLst*)&mwsfd_trentry, 59940};
const u32 mwsfd_siz_mwplyhn = 0x690;
/* Names in the trace records */
static const char sTrFunc_mwPlyInitSfdFx[] = "mwPlyInitSfdFx"; // name-guess
static const char sTrFunc_mwPlyFinishSfdFx[] = "mwPlyFinishSfdFx"; // name-guess
static const char sTrFunc_mwPlyCreateSofdec[] = "mwPlyCreateSofdec"; // name-guess
static const char sTrArg_cpara_members[] = "cpara_members"; // name-guess
static const char sTrArg_mwply[] = "mwply"; // name-guess
static const char sTrFunc_mwPlyDestroy[] = "mwPlyDestroy"; // name-guess
static const char sTrFunc_mwPlyStartFname[] = "mwPlyStartFname"; // name-guess
static const char sTrArg_fname[] = "fname"; // name-guess
static const char sTrFunc_mwPlyStartFnameRange[] = "mwPlyStartFnameRange"; // name-guess
static const char sTrArg_offset_sct[] = "offset_sct"; // name-guess
static const char sTrArg_range_sct[] = "range_sct"; // name-guess
static const char sTrFunc_mwPlyStartMem[] = "mwPlyStartMem"; // name-guess
static const char sTrArg_addr[] = "addr"; // name-guess
static const char sTrArg_len[] = "len"; // name-guess
static const char sTrFunc_mwPlyStartSj[] = "mwPlyStartSj"; // name-guess
static const char sTrArg_sji[] = "sji"; // name-guess
static const char sTrFunc_mwPlyStartAfs[] = "mwPlyStartAfs"; // name-guess
static const char sTrArg_patid[] = "patid"; // name-guess
static const char sTrArg_fid[] = "fid"; // name-guess
static const char sTrFunc_mwPlyStartFnameLp[] = "mwPlyStartFnameLp"; // name-guess
static const char sTrFunc_mwPlyReleaseLp[] = "mwPlyReleaseLp"; // name-guess
static const char sTrFunc_mwPlyStartAfsLp[] = "mwPlyStartAfsLp"; // name-guess
static const char sTrFunc_mwPlyStartFnameRangeLp[] = "mwPlyStartFnameRangeLp"; // name-guess
static const char sTrFunc_mwPlyEntryFname[] = "mwPlyEntryFname"; // name-guess
static const char sTrFunc_mwPlyStartSeamless[] = "mwPlyStartSeamless"; // name-guess
static const char sTrFunc_mwPlyReleaseSeamless[] = "mwPlyReleaseSeamless"; // name-guess
static const char sTrFunc_mwPlySetSeamlessLp[] = "mwPlySetSeamlessLp"; // name-guess
static const char sTrArg_flag[] = "flag"; // name-guess
static const char sTrFunc_mwPlyStop[] = "mwPlyStop"; // name-guess
static const char sTrFunc_mwPlyRequestStop[] = "mwPlyRequestStop"; // name-guess
static const char sTrFunc_MWSFSVM_Error[] = "MWSFSVM_Error"; // name-guess
static const char sTrArg_errstr[] = "errstr"; // name-guess
static const char sTrFunc_MWSFSVM_GotoIdleBorder[] = "MWSFSVM_GotoIdleBorder"; // name-guess
static const char sTrFunc_MWSFSVR_VsyncThrdProc[] = "MWSFSVR_VsyncThrdProc"; // name-guess
static const char sTrArg_remain_work_flag[] = "remain_work_flag"; // name-guess
static const char sTrFunc_MWSFSVR_MainThrdProc[] = "MWSFSVR_MainThrdProc"; // name-guess
static const char sTrFunc_MWSFSVR_IdleThrdProc[] = "MWSFSVR_IdleThrdProc"; // name-guess
static const char sTrFunc_MWSFSVR_DecodeServer[] = "MWSFSVR_DecodeServer"; // name-guess
static const char sTrFunc_mwsfd_ExecSvrHndl[] = "mwsfd_ExecSvrHndl"; // name-guess
static const char sTrFunc_mwSfdVsync[] = "mwSfdVsync"; // name-guess

SfdTrcRec sTraceInitSfdFx = {
    sTrFunc_mwPlyInitSfdFx, {0}, {0}
};
SfdTrcRec sTraceCreateSofdec = {
    sTrFunc_mwPlyCreateSofdec,
    {0, 1, {{NULL, 10, sTrArg_cpara_members}}},
    {0, 1, {{NULL, 11, sTrArg_mwply}}}
};
SfdTrcRec sTraceDestroy = {
    sTrFunc_mwPlyDestroy,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceStartFname = {
    sTrFunc_mwPlyStartFname,
    {0, 2, {{NULL, 11, sTrArg_mwply}, {NULL, 10, sTrArg_fname}}},
    {0}
};
SfdTrcRec sTraceStartFnameLp = {
    sTrFunc_mwPlyStartFnameLp,
    {0, 2, {{NULL, 11, sTrArg_mwply}, {NULL, 10, sTrArg_fname}}},
    {0}
};
SfdTrcRec sTraceReleaseLp = {
    sTrFunc_mwPlyReleaseLp,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceEntryFname = {
    sTrFunc_mwPlyEntryFname,
    {0, 2, {{NULL, 11, sTrArg_mwply}, {NULL, 10, sTrArg_fname}}},
    {0}
};
SfdTrcRec sTraceStartSeamless = {
    sTrFunc_mwPlyStartSeamless,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceReleaseSeamless = {
    sTrFunc_mwPlyReleaseSeamless,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceSetSeamlessLp = {
    sTrFunc_mwPlySetSeamlessLp,
    {0, 2, {{NULL, 11, sTrArg_mwply}, {NULL, 4, sTrArg_flag}}},
    {0}
};
SfdTrcRec sTraceStop = {
    sTrFunc_mwPlyStop,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceRequestStop = {
    sTrFunc_mwPlyRequestStop,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0}
};
SfdTrcRec sTraceSvmError = {
    sTrFunc_MWSFSVM_Error,
    {0, 1, {{NULL, 10, sTrArg_errstr}}},
    {0}
};
SfdTrcRec sTraceGotoIdleBorder = {
    sTrFunc_MWSFSVM_GotoIdleBorder, {0}, {0}
};
SfdTrcRec mwply_svm_handle_block = {
    sTrFunc_MWSFSVR_VsyncThrdProc,
    {0},
    {0, 1, {{NULL, 4, sTrArg_remain_work_flag}}}
};
SfdTrcRec sTraceMainThrd = {
    sTrFunc_MWSFSVR_MainThrdProc,
    {0},
    {0, 1, {{NULL, 4, sTrArg_remain_work_flag}}}
};
SfdTrcRec sTraceIdleThrd = {
    sTrFunc_MWSFSVR_IdleThrdProc,
    {0},
    {0, 1, {{NULL, 4, sTrArg_remain_work_flag}}}
};
SfdTrcRec sTraceDecodeServer = {
    sTrFunc_MWSFSVR_DecodeServer,
    {0},
    {0, 1, {{NULL, 4, sTrArg_remain_work_flag}}}
};
SfdTrcRec sTraceExecSvrHndl = {
    sTrFunc_mwsfd_ExecSvrHndl,
    {0, 1, {{NULL, 11, sTrArg_mwply}}},
    {0, 1, {{NULL, 4, sTrArg_remain_work_flag}}}
};
SfdTrcRec mwsfdsvr_player_server_slot = {
    sTrFunc_mwSfdVsync, {0}, {0}
};

u32 mwsfd_init_cnt = 0;
s32 mwsfd_init_flag = 0;
SfdTraceCtx* gpMwPlyTraceCb = NULL;
MWSFDLibWork mwsfd_libwork = {0};
static const char* cri_verstr_ptr = NULL;
MWSFDPLY* mwsfd_err_mwsfdhn = NULL;
SfdHandle* mwsfd_err_sfdhn = NULL;
s32 mwg_sfd_errcnt = 0;
s32 mwg_sfd_errcode[16] = {0};
char mwg_sfd_errstr[0x100];

static void mwsflib_InitLibWork(MwsfdInitPrm* prm);
s32 mwPlySfdInit(s32 vsyncRate);

MWSFDLibWork* MWSFLIB_GetLibWorkPtr(void) { return &mwsfd_libwork; }

void mwsflib_LscErrFunc(void* obj, const char* msg) { MWSFSVM_Error(msg); }

/* Initialize the Sofdec movie playback system. Called once (refcounted via
 * the control block); the prm supplies the frame rate and SFD init fields. */
void mwPlyInitSfdFx(MwsfdInitPrm* prm) {
    MwsfdInitPrm initPrm;
    s32 v;

    if (prm == NULL) {
        MWSFSVM_Error("E1122611 mwPlyInitSfdFx: iprm is NULL.");
        return;
    }
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceInitSfdFx.entry);
    }
    memset(&initPrm, 0, sizeof(initPrm));
    initPrm.fps = prm->fps;
    {
        MwsfdInitPrm* pInit = &initPrm;
        initPrm.dispCycle = 1;
        initPrm.dispLatency = 1;
        initPrm.decSvr = prm->decSvr;
        initPrm.field_0x10 = prm->field_0x10;
        initPrm.field_0x14 = prm->field_0x14;
        initPrm.field_0x18 = prm->field_0x18;
        initPrm.field_0x1c = prm->field_0x1c;
        cri_verstr_ptr = mwsfd_ver_str.build;
        MWSFSVM_Init();

        initPrm.dispLatency = initPrm.dispLatency - 2;
        if (initPrm.dispLatency < 0)
            initPrm.dispLatency = 0;

        if (mwsfd_init_cnt == 0) {
            ADXT_Init();
            SJRBF_Init();
            SJMEM_Init();
            SJUNI_Init();
            if (MWSTM_SetTrSct() != 0) {
                mwsfd_libwork.errCode = -101;
                MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
            }
            mwsflib_InitLibWork(pInit);
            mwg_vcnt = 0;
            v = (s32)(1000.0f * initPrm.fps + 0.5f);
            if (mwPlySfdInit(v) != 0) {
                MWSFSVM_Error("ERR20010421A mwPlyInitSfdFx");
            }
            mwsfd_init_flag = 1;
            MWSFD_SetCond(NULL, 0x1B, (s32)initPrm.fps);
            MWSFD_SetCond(NULL, 7, 1);
            LSC_Init();
            LSC_EntryErrFunc(mwsflib_LscErrFunc, NULL);
            MWSFSFX_Init();
            MWSFSVM_EntryIdVfunc(2, MWSFSVR_VsyncThrdProc, NULL, "MWSFSVR_VsyncThrdProc");
            MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, NULL, "MWSFSVR_MainThrdProc");
            MWSFSVM_EntryIdleFunc(MWSFSVR_IdleThrdProc, NULL, "MWSFSVR_IdleThrdProc");
        }
    }
    mwsfd_init_cnt++;
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceInitSfdFx.exit);
    }
}

static void mwsflib_InitLibWork(MwsfdInitPrm* prm) {
    MWSFDLibWork* w = &mwsfd_libwork;
    memset(w, 0, sizeof(*w));
    MWSFSVR_SetMwsfdSvrFlg(0);
    w->vsyncFlg = 0;
    if (prm != NULL) {
        w->fps = prm->fps;
        w->dispCycle = prm->dispCycle;
        w->dispLatency = prm->dispLatency;
        w->decSvr = prm->decSvr;
    } else {
        w->fps = 59.94f;
        w->dispCycle = 1;
        w->dispLatency = 1;
        w->decSvr = 0;
    }
    w->usePicUsr = 1;
    w->pauseBdr = 0;
    w->prohibitSvr = 0;
}

s32 MWSFD_GetUsePicUsr(void) {
    return mwsfd_libwork.usePicUsr;
}

s32 MWSFD_GetPauseBdr(void) {
    return mwsfd_libwork.pauseBdr;
}

s32 MWSFLIB_SetErrCode(s32 code) {
    mwsfd_libwork.errCode = code;
    if (code == 0) return 0;
    return code;
}

/* Returns 0 or an error code, which is also recorded in the library work */
s32 mwPlySfdInit(s32 vsyncRate) {
    SfdInitCfg cfg = mwsfd_initsfdpara;

    cfg.vsyncRate = vsyncRate;

    if (SFD_IsVersionCompatible("2.119", 0x39B0) != 1) {
        MWSFSVM_Error("E011081 mwPlySfdInit: Not compatible SFD Version.");
        return -1;
    }
    if (SFD_SetErrFn(NULL, MWSFLIB_SfdErrFunc, NULL) != 0) {
        mwsfd_libwork.errCode = -303;
        return -303;
    }
    if (SFD_Init(&cfg) != 0) {
        mwsfd_libwork.errCode = -301;
        return -301;
    }
    return 0;
}

/* SFD error callback: records the error in the ring buffer and formats a
 * message (per error code) for the SVM error hook. */
void MWSFLIB_SfdErrFunc(void* obj, s32 err) {
    MWSFDPLY* h = obj;
    s32 cnt;
    SfdHandle* sfdhn;

    if (h != NULL) {
        sfdhn = mwPlyGetSfdHn(h);
        mwsfd_err_mwsfdhn = h;
        mwsfd_err_sfdhn = sfdhn;
    } else {
        h = NULL;
        sfdhn = NULL;
        mwsfd_err_mwsfdhn = h;
        mwsfd_err_sfdhn = sfdhn;
    }
    if (err != 0) {
        cnt = mwg_sfd_errcnt;
        mwg_sfd_errcode[cnt] = err;
        if (cnt < 0xF)
            mwg_sfd_errcnt = cnt + 1;
    }
    switch (err) {
    case -3:
    case -2:
        sprintf(mwg_sfd_errstr, "DATA ERROR(%08X)", err);
        break;
    case 0xFF000431:
    case 0xFF000F5B:
        sprintf(mwg_sfd_errstr, "DEC ERROR(%08X): %s", err, SFD_GetDecErrMsg());
        break;
    case 0xFF000F17:
    case 0xFF000F18: {
        s32 validSize = 0;
        s32 width = 0;
        s32 height = 0;
        if (h != NULL && h->frmFx[0].state == 1) {
            width = h->frmFx[0].elemW;
            height = h->frmFx[0].elemH;
            if (width > 0 && height > 0)
                validSize = 1;
        }
        if (validSize == 0)
            sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is short. Increase this value.", err, width, height);
        else
            sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is short. This movie size is %d x %d.", err, width, height);
        break;
    }
    case 0xFF000408:
    case 0xFF00040C:
    case 0xFF000F1C:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Read buffer is small. Increase 'max_bps' of creation parameter.", err);
        break;
    case 0xFF000F15:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Frame pool size is incorrect. Set positive integer to 'nfrm_pool_wk' of creation parameter.", err);
        break;
    case 0xFF000C04:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Number of ADXT handles exceeds its maximum number. MWPLY handle uses one ADXT handle(stereo) for MWSFD_FTYPE_SFD.", err);
        break;
    case 0xFF000F1F:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): mwPlyRelFrm() was called twice to the same frame ID.", err);
        break;
    case 0xFF000F04:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X): Decode picture error. For example, this library can't decode MPEG-2 video.", err);
        break;
    default:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X)", err);
        break;
    }
    MWSFSVM_Error(mwg_sfd_errstr);
}

// Library initialisation, error handling and trace records of the movie player.
// libs/CriWare/src/sofdec/mwply/mwsfdlib.c

#include <harness_catalog.h>
#include <stdio.h>
#include <string.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"
#include "libs/CriWare/src/sofdec/sfdcore/sfd/sfd_api.h"
#include "libs/CriWare/src/sofdec/mwply/mwsfd_types.h"

/* Real CriWare rodata objects (JP map names, global linkage). */
const struct { char build[0x30]; char append[0x24]; } mwsfd_ver_str = {{"\nMWSFD/WII Ver.4.95 Build:Oct 28 2009 21:13:31\n"}, {"Append: MW4302 WII30Jul2008Patch04\n"}};
extern const SfdTrIf SFD_tr_in_mem;
extern const SfdTrIf SFD_tr_sd_mps;
extern const SfdTrIf SFD_tr_vd_mpv;
extern const SfdTrIf SFD_tr_vo_manu;
extern const SfdTrIf SFD_tr_ad_adxt;
extern const SfdTrIf SFD_tr_ao_auto_p;
extern const SfdTrIf SFD_tr_uo;

/* Transfer modules linked into the player. */
const SfdTrLst mwsfd_trentry = {{
    &SFD_tr_in_mem, &SFD_tr_sd_mps, &SFD_tr_vd_mpv, &SFD_tr_vo_manu,
    &SFD_tr_ad_adxt, &SFD_tr_ao_auto_p, &SFD_tr_uo,
}};
const SfdInitCfg mwsfd_initsfdpara = {(SfdTrLst*)&mwsfd_trentry, 59940};
const u32 mwsfd_siz_mwplyhn = 0x690;
/* Real compiler string-table objects (JP map, local linkage). */
__attribute__((aligned(4))) static const struct { char s0[0x10]; char s1[0x14]; } sMwPlyInitSfdFx_09C = {{"mwPlyInitSfdFx"},{"mwPlyFinishSfdFx"}};
__attribute__((aligned(8))) static const struct { char s0[0x14]; char s1[0x10]; } sMwPlyCreateSofdec_0C0 = {{"mwPlyCreateSofdec"},{"cpara_members"}};
__attribute__((aligned(4))) static const struct { char s0[0x8]; char s1[0x14]; } sMwply_0E4 = {{"mwply"},{"mwPlyDestroy"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyStartFname_100 = {{"mwPlyStartFname"}};
__attribute__((aligned(8))) static const struct { char s[0x8]; } sFname_110 = {{"fname"}};
__attribute__((aligned(8))) static const struct { char s[0x18]; } sMwPlyStartFnameRange_118 = {{"mwPlyStartFnameRange"}};
__attribute__((aligned(8))) static const struct { char s0[0xC]; char s1[0xC]; } sOffset_sct_130 = {{"offset_sct"},{"range_sct"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyStartMem_148 = {{"mwPlyStartMem"}};
__attribute__((aligned(8))) static const struct { char s[0x8]; } sAddr_158 = {{"addr"}};
__attribute__((aligned(8))) static const struct { char s0[0x4]; char s1[0x10]; char s2[0x4]; } sLen_160 = {{"len"},{"mwPlyStartSj"},{"sji"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyStartAfs_178 = {{"mwPlyStartAfs"}};
__attribute__((aligned(8))) static const struct { char s[0x8]; } sPatid_188 = {{"patid"}};
__attribute__((aligned(8))) static const struct { char s0[0x4]; char s1[0x14]; } sFid_190 = {{"fid"},{"mwPlyStartFnameLp"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyReleaseLp_1A8 = {{"mwPlyReleaseLp"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyStartAfsLp_1B8 = {{"mwPlyStartAfsLp"}};
__attribute__((aligned(8))) static const struct { char s[0x18]; } sMwPlyStartFnameRangeLp_1C8 = {{"mwPlyStartFnameRangeLp"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMwPlyEntryFname_1E0 = {{"mwPlyEntryFname"}};
__attribute__((aligned(8))) static const struct { char s0[0x14]; char s1[0x18]; } sMwPlyStartSeamless_1F0 = {{"mwPlyStartSeamless"},{"mwPlyReleaseSeamless"}};
__attribute__((aligned(4))) static const struct { char s0[0x14]; char s1[0x8]; } sMwPlySetSeamlessLp_21C = {{"mwPlySetSeamlessLp"},{"flag"}};
__attribute__((aligned(8))) static const struct { char s0[0xC]; char s1[0x14]; } sMwPlyStop_238 = {{"mwPlyStop"},{"mwPlyRequestStop"}};
__attribute__((aligned(8))) static const struct { char s[0x10]; } sMWSFSVM_Error_258 = {{"MWSFSVM_Error"}};
__attribute__((aligned(8))) static const struct { char s[0x8]; } sErrstr_268 = {{"errstr"}};
__attribute__((aligned(8))) static const struct { char s[0x18]; } sMWSFSVM_GotoIdleBorder_270 = {{"MWSFSVM_GotoIdleBorder"}};
__attribute__((aligned(8))) static const struct { char s[0x18]; } sMWSFSVR_VsyncThrdProc_288 = {{"MWSFSVR_VsyncThrdProc"}};
__attribute__((aligned(8))) static const struct { char s0[0x14]; char s1[0x18]; } sRemain_work_flag_2A0 = {{"remain_work_flag"},{"MWSFSVR_MainThrdProc"}};
__attribute__((aligned(4))) static const struct { char s0[0x18]; char s1[0x18]; char s2[0x14]; } sMWSFSVR_IdleThrdProc_2CC = {{"MWSFSVR_IdleThrdProc"},{"MWSFSVR_DecodeServer"},{"mwsfd_ExecSvrHndl"}};
__attribute__((aligned(8))) static const struct { char name[0xC]; } sMwSfdVsyncPool = {{"mwSfdVsync"}};


/* Real .data trace records (0x805660D8..0x80567168, 20 * 0xD4 = 0x1090 bytes). */
__attribute__((aligned(8))) SfdTrcRec sTraceInitSfdFx = {
    sMwPlyInitSfdFx_09C.s0, {0}, {0}
};
SfdTrcRec sTraceCreateSofdec = {
    sMwPlyCreateSofdec_0C0.s0,
    {0, 1, {{0, 10, sMwPlyCreateSofdec_0C0.s1}}},
    {0, 1, {{0, 11, sMwply_0E4.s0}}}
};
SfdTrcRec sTraceDestroy = {
    sMwply_0E4.s1,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceStartFname = {
    sMwPlyStartFname_100.s,
    {0, 2, {{0, 11, sMwply_0E4.s0}, {0, 10, sFname_110.s}}},
    {0}
};
SfdTrcRec sTraceStartFnameLp = {
    sFid_190.s1,
    {0, 2, {{0, 11, sMwply_0E4.s0}, {0, 10, sFname_110.s}}},
    {0}
};
SfdTrcRec sTraceReleaseLp = {
    sMwPlyReleaseLp_1A8.s,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceEntryFname = {
    sMwPlyEntryFname_1E0.s,
    {0, 2, {{0, 11, sMwply_0E4.s0}, {0, 10, sFname_110.s}}},
    {0}
};
SfdTrcRec sTraceStartSeamless = {
    sMwPlyStartSeamless_1F0.s0,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceReleaseSeamless = {
    sMwPlyStartSeamless_1F0.s1,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceSetSeamlessLp = {
    sMwPlySetSeamlessLp_21C.s0,
    {0, 2, {{0, 11, sMwply_0E4.s0}, {0, 4, sMwPlySetSeamlessLp_21C.s1}}},
    {0}
};
SfdTrcRec sTraceStop = {
    sMwPlyStop_238.s0,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceRequestStop = {
    sMwPlyStop_238.s1,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0}
};
SfdTrcRec sTraceSvmError = {
    sMWSFSVM_Error_258.s,
    {0, 1, {{0, 10, sErrstr_268.s}}},
    {0}
};
SfdTrcRec sTraceGotoIdleBorder = {
    sMWSFSVM_GotoIdleBorder_270.s, {0}, {0}
};
SfdTrcRec mwply_svm_handle_block = {
    sMWSFSVR_VsyncThrdProc_288.s,
    {0},
    {0, 1, {{0, 4, sRemain_work_flag_2A0.s0}}}
};
SfdTrcRec sTraceMainThrd = {
    sRemain_work_flag_2A0.s1,
    {0},
    {0, 1, {{0, 4, sRemain_work_flag_2A0.s0}}}
};
SfdTrcRec sTraceIdleThrd = {
    sMWSFSVR_IdleThrdProc_2CC.s0,
    {0},
    {0, 1, {{0, 4, sRemain_work_flag_2A0.s0}}}
};
SfdTrcRec sTraceDecodeServer = {
    sMWSFSVR_IdleThrdProc_2CC.s1,
    {0},
    {0, 1, {{0, 4, sRemain_work_flag_2A0.s0}}}
};
SfdTrcRec sTraceExecSvrHndl = {
    sMWSFSVR_IdleThrdProc_2CC.s2,
    {0, 1, {{0, 11, sMwply_0E4.s0}}},
    {0, 1, {{0, 4, sRemain_work_flag_2A0.s0}}}
};
SfdTrcRec mwsfdsvr_player_server_slot = {
    sMwSfdVsyncPool.name, {0}, {0}
};

/* Real .bss globals (0x805FF398..0x806029F0, total 0x3658 bytes). */
__attribute__((aligned(8))) u32 mwsfd_global = 0;       /* +0x0000 */
s32 mwply_vsync_enabled = 0;                             /* +0x0004 */
SfdTraceCtx* gpMwPlyTraceCb = NULL;                      /* +0x0008 */
static u32 sMwsfdBssPad_0C = 0;                          /* +0x000C */
MWSFDLibWork sMwsfdLibWork = {0};                        /* +0x0010 .. +0x3507 */
static const void* sMwsfdVerPtr = NULL;                  /* +0x3508 */
static MWSFDPLY* sMwsfdErrHndl = NULL;                       /* +0x350C */
static SfdHandle* sMwsfdErrSfdHn = NULL;                      /* +0x3510 */
static s32 sMwsfdErrCount = 0;                           /* +0x3514 */
static s32 sMwsfdErrStack[16] = {0};                     /* +0x3518 .. +0x3557 */
static char sMwsfdErrMsg[0x100];                         /* +0x3558 .. +0x3657 */

/* mwsfdsvr.c */
extern u32 mwg_vcnt;

void ADXT_Init(void);
void SJRBF_Init(void);
void SJMEM_Init(void);
void SJUNI_Init(void);

static void mwsflib_InitLibWork(MwsfdInitPrm* prm);
s32 mwPlySfdInit(s32 vsyncRate);

MWSFDLibWork* MWSFLIB_GetLibWorkPtr(void) { return &sMwsfdLibWork; }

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
        sMwsfdVerPtr = &mwsfd_ver_str;
        MWSFSVM_Init();

        initPrm.dispLatency = initPrm.dispLatency - 2;
        if (initPrm.dispLatency < 0)
            initPrm.dispLatency = 0;

        if (mwsfd_global == 0) {
            ADXT_Init();
            SJRBF_Init();
            SJMEM_Init();
            SJUNI_Init();
            if (MWSTM_SetTrSct() != 0) {
                sMwsfdLibWork.errCode = -101;
                MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
            }
            mwsflib_InitLibWork(pInit);
            mwg_vcnt = 0;
            v = (s32)(1000.0f * initPrm.fps + 0.5f);
            if (mwPlySfdInit(v) != 0) {
                MWSFSVM_Error("ERR20010421A mwPlyInitSfdFx");
            }
            mwply_vsync_enabled = 1;
            MWSFD_SetCond(NULL, 0x1B, (s32)initPrm.fps);
            MWSFD_SetCond(NULL, 7, 1);
            LSC_Init();
            LSC_EntryErrFunc(mwsflib_LscErrFunc, NULL);
            MWSFSFX_Init();
            MWSFSVM_EntryIdVfunc(2, MWSFSVR_VsyncThrdProc, NULL, "MWSFSVR_VsyncThrdProc");
            MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, NULL, "MWSFSVR_MainThrdProc");
            MWSFSVM_EntryIdleFunc(criware_803A2908, NULL, "MWSFSVR_IdleThrdProc");
        }
    }
    mwsfd_global++;
    if (gpMwPlyTraceCb != NULL) {
        gpMwPlyTraceCb->vtbl->trace(gpMwPlyTraceCb, &sTraceInitSfdFx.exit);
    }
}

static void mwsflib_InitLibWork(MwsfdInitPrm* prm) {
    MWSFDLibWork* w = &sMwsfdLibWork;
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
    return sMwsfdLibWork.usePicUsr;
}

s32 MWSFD_GetPauseBdr(void) {
    return sMwsfdLibWork.pauseBdr;
}

s32 MWSFLIB_SetErrCode(s32 code) {
    sMwsfdLibWork.errCode = code;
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
    if (criware_803C0D94(NULL, MWSFLIB_SfdErrFunc, NULL) != 0) {
        sMwsfdLibWork.errCode = -303;
        return -303;
    }
    if (SFD_Init(&cfg) != 0) {
        sMwsfdLibWork.errCode = -301;
        return -301;
    }
    return 0;
}

/* SFD error callback: records the error in the ring buffer and formats a
 * message (per error code) for the SVM error hook. */
void MWSFLIB_SfdErrFunc(void* obj, s32 err) {
    MWSFDPLY* h = obj;
    s32 c;
    SfdHandle* sfdhn;

    if (h != NULL) {
        sfdhn = mwPlyGetSfdHn(h);
        sMwsfdErrHndl = h;
        sMwsfdErrSfdHn = sfdhn;
    } else {
        h = NULL;
        sfdhn = NULL;
        sMwsfdErrHndl = h;
        sMwsfdErrSfdHn = sfdhn;
    }
    if (err != 0) {
        c = sMwsfdErrCount;
        sMwsfdErrStack[c] = err;
        if (c < 0xF)
            sMwsfdErrCount = c + 1;
    }
    switch (err) {
    case -3:
    case -2:
        sprintf(sMwsfdErrMsg, "DATA ERROR(%08X)", err);
        break;
    case 0xFF000431:
    case 0xFF000F5B:
        sprintf(sMwsfdErrMsg, "DEC ERROR(%08X): %s", err, fn_803C3300());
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
            sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is short. Increase this value.", err, width, height);
        else
            sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is short. This movie size is %d x %d.", err, width, height);
        break;
    }
    case 0xFF000408:
    case 0xFF00040C:
    case 0xFF000F1C:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): Read buffer is small. Increase 'max_bps' of creation parameter.", err);
        break;
    case 0xFF000F15:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): Frame pool size is incorrect. Set positive integer to 'nfrm_pool_wk' of creation parameter.", err);
        break;
    case 0xFF000C04:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): Number of ADXT handles exceeds its maximum number. MWPLY handle uses one ADXT handle(stereo) for MWSFD_FTYPE_SFD.", err);
        break;
    case 0xFF000F1F:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): mwPlyRelFrm() was called twice to the same frame ID.", err);
        break;
    case 0xFF000F04:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X): Decode picture error. For example, this library can't decode MPEG-2 video.", err);
        break;
    default:
        sprintf(sMwsfdErrMsg, "SFD ERROR(%08X)", err);
        break;
    }
    MWSFSVM_Error(sMwsfdErrMsg);
}

// ADXT library: start and end.
// libs/CriWare/src/adx/adxt/adx_inis.c

#include <harness_catalog.h>
#include <string.h>
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"
#include "libs/CriWare/src/adx/adxf/adxf.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_errs.h"
#include "libs/CriWare/src/adx/svm/svm.h"

s32 adxt_init_cnt = 0;
s32 adxt_svr_id = 0;
s32 adxt_svr_main_id = 0;
s32 adxt_output_mono_flag = 0;
s32 adxt_svr_fs_id = 0;
s32 adxt_vsync_cnt = 0;
static const char* cri_verstr_ptr = NULL;
ADXT adxt_obj[ADXT_MAX_HN] = {{0}};
// JP map name adxt_build (.rodata, size 0x54, align 8) owns this pair of build stamps.
const struct { char build[0x30]; char append[0x24]; } adxt_build = {
    {"\nADXT/WII Ver.10.94 Build:Oct 28 2009 21:11:20\n"},
    {"Append: MW4302 WII30Jul2008Patch04\n"},
};

// Forward declarations for SVM functions

void SJUNI_Init(void);
void SJUNI_Finish(void);
void SJRBF_Init(void);
void SJRBF_Finish(void);
void SJMEM_Init(void);
void SJMEM_Finish(void);
char* criCrw_GetVersion(void);
void ADXT_ExecLscSvr(void);

// Errors of the libraries below are reported as errors of this one.
void adxini_rnaerr_cbfn(void* obj, const char* msg) { ADXERR_CallErrFunc1_(msg); }

void adxini_lscerr_cbfn(void* obj, const char* msg) { ADXERR_CallErrFunc1_(msg); }

s32 adxt_exec_main_thrd(void* obj) {
    ADXT_ExecLscSvr();
    return 0;
}

s32 adxt_exec_tsvr(void* obj) {
    ADXT_ExecServer();
    return 0;
}

s32 adxt_exec_fssvr(void* obj) {
    ADXT_ExecFsSvr();
    return 0;
}

// Registers the tsvr, fssvr and main thread servers with SVM.
static void adxini_SetCbSvr(void) {
    SVM_SetCbSvrIdWithString(2, 1, adxt_exec_tsvr, 0, "adxt_exec_tsvr");
    adxt_svr_fs_id =
        SVM_SetCbSvrWithString(4, adxt_exec_fssvr, 0, "adxt_exec_fssvr");
    adxt_svr_main_id =
        SVM_SetCbSvrWithString(5, adxt_exec_main_thrd, 0,
                               "adxt_exec_main_thrd");
}

// One-time initialization of all ADX subsystems.
// Uses a refcount so repeated calls are no-ops until ADXT_Finish matches.
void ADXT_Init(void) {
    cri_verstr_ptr = adxt_build.build;
    criCrw_GetVersion();

    // Only perform full init on the first call (refcount == 0).
    if (adxt_init_cnt == 0) {
    ADXCRS_Init();
    ADXCRS_Lock();
    SJUNI_Init();
    SJRBF_Init();
    SJMEM_Init();
    ADXERR_Init();
    ADXSTM_Init();
    ADXSJD_Init();
    ADXF_Init();
    ADXRNA_Init();
    LSC_Init();
    SVM_Init();

    // Register error callbacks for RNA and LSC subsystems.
    ADXRNA_EntryErrFunc(adxini_rnaerr_cbfn, NULL);
    LSC_EntryErrFunc(adxini_lscerr_cbfn, NULL);

    // Clear the handle array.
    memset(adxt_obj, 0, sizeof(adxt_obj));

    adxini_SetCbSvr();

    adxt_vsync_cnt = 0;
    adxt_output_mono_flag = 0;
    ADXT_SetDefSvrFreq(60);
    ADXCRS_Unlock();
    }

    adxt_init_cnt += 1;
}

// Tears down all ADX subsystems when refcount reaches zero.
void ADXT_Finish(void) {
    ADXT* adxt;
    s32 i;

    // If refcount is already zero, report error and return.
    if (adxt_init_cnt <= 0) {
        SVM_CallErr1("E2006100201: ADXT_Finish function has been executed before initialization.");
        return;
    }

    // Decrement refcount; only perform full teardown when it reaches zero.
    if (--adxt_init_cnt != 0) {
        return;
    }

    ADXT_DestroyAll();
    ADXRNA_Finish();
    ADXF_Finish();
    ADXSTM_Finish();
    LSC_Finish();

    ADXCRS_Lock();
    SVM_DelCbSvr(2, 1);
    SVM_DelCbSvr(4, adxt_svr_fs_id);
    SVM_DelCbSvr(5, adxt_svr_main_id);
    SVM_Finish();
    ADXSJD_Finish();
    ADXERR_Finish();
    SJMEM_Finish();
    SJRBF_Finish();
    SJUNI_Finish();
    ADXCRS_Unlock();
    ADXCRS_Finish();

    // ADXT_DestroyAll() has emptied the table; whatever is left is a bug.
    adxt = adxt_obj;
    for (i = 0; i < ADXT_MAX_HN; i++) {
        if (adxt->used != 0) {
            SVM_CallErr1("E2005041230: ADXT handle is still active.");
            ADXT_Destroy(adxt);
        }
        adxt++;
    }
}

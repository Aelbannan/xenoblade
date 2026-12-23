// ADXT library: the file server.
// libs/CriWare/src/adx/adxt/adx_fsvr.c

#include <harness_catalog.h>
#include "libs/CriWare/src/adx/adxf/adxf.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_stmc.h"
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"

// Names of the JP symbol map
s32 adxt_fssvr_enter_cnt = 0;
s32 adxt_fsst_enter_cnt = 0;
void (*adxt_fs_svr_start_cb)(void*);
void* adxt_fs_svr_start_cb_obj;
void (*adxt_fs_svr_end_cb)(void*);
void* adxt_fs_svr_end_cb_obj;

// Wrapper that enters/leaves the ADX critical section around adxt_ExecFsSvr.
void ADXT_ExecFsSvr(void) {
    ADXCRS_Enter();
    adxt_ExecFsSvr();
    ADXCRS_Leave();
}

// Internal ADX file server state machine.
// Guards against re-entry via the state field, invokes an optional pre-callback,
// sequences through ADX subsystem servers (STM, F) with state updates, then
// invokes an optional post-callback and resets state to 0.
void adxt_ExecFsSvr(void) {
    ADXCRS_Lock();
    if (adxt_fssvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_fssvr_enter_cnt = 1;
    ADXCRS_Unlock();

    if (adxt_fs_svr_start_cb) {
        adxt_fs_svr_start_cb(adxt_fs_svr_start_cb_obj);
    }

    adxt_fssvr_enter_cnt = 3;
    ADXSTM_ExecFsSvr();
    adxt_fssvr_enter_cnt = 4;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 5;
    ADXF_ExecServer();
    adxt_fssvr_enter_cnt = 6;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 7;
    ADXSTM_ExecFsSvr();
    adxt_fssvr_enter_cnt = 9;
    ADXSTM_ExecFsIdle();

    adxt_fssvr_enter_cnt = 0;
    if (adxt_fs_svr_end_cb) {
        adxt_fs_svr_end_cb(adxt_fs_svr_end_cb_obj);
    }
}

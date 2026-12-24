// Server of the seamless playback controllers.
// libs/CriWare/src/adx/adxt/adx_lsc.c

#include <types.h>
#include "libs/CriWare/src/adx/lsc/lsc.h"
#include "libs/CriWare/src/adx/adxt/adx_crs.h"
#include "libs/CriWare/src/adx/adxt/adx_tlk.h"

void (*adxt_lsc_svr_start_cb)(void* obj);
void* adxt_lsc_svr_start_cb_obj;
void (*adxt_lsc_svr_end_cb)(void* obj);
void* adxt_lsc_svr_end_cb_obj;

void ADXT_ExecLscSvr(void) {
    ADXCRS_Enter();
    if (adxt_lsc_svr_start_cb != NULL) {
        adxt_lsc_svr_start_cb(adxt_lsc_svr_start_cb_obj);
    }
    LSC_ExecServer();
    if (adxt_lsc_svr_end_cb != NULL) {
        adxt_lsc_svr_end_cb(adxt_lsc_svr_end_cb_obj);
    }
    ADXCRS_Leave();
}

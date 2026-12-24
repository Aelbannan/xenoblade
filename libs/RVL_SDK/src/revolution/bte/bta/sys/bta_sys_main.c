// RVL_SDK/src/revolution/bte/bta/sys/bta_sys_main

#include <harness_catalog.h>

#include <string.h>

#include "revolution/bte/bta/sys/bta_sys_int.h"
#include "revolution/bte/bta/dm/bta_dm_int.h"
#include "revolution/bte/bta/dm/bta_dm_int.h"
#include "revolution/bte/bta/dm/bta_dm_int.h"
#include "revolution/bte/bta/dm/bta_dm_int.h"
#include "revolution/bte/gki/common/gki.h"
#include "revolution/bte/include/bt_trace.h"

tBTA_SYS_CB bta_sys_cb;

UINT8 appl_trace_level;

void bta_sys_init(void) {
    memset(&bta_sys_cb, 0, sizeof(tBTA_SYS_CB));
    /* retail config built with REVOLUTION defined: BTA_SYS_TIMER_PERIOD = 1000 */
    ptim_init(&bta_sys_cb.ptim_cb, 1000, p_bta_sys_cfg->timer);
    bta_sys_cb.task_id = GKI_get_taskid();
    appl_trace_level = p_bta_sys_cfg->trace_level;
}

void bta_sys_event(BT_HDR *p_msg) {
    UINT8 id;
    BOOLEAN freebuf = TRUE;

    if (appl_trace_level >= 4) {
        LogMsg_1(0x503, "BTA got event 0x%x", p_msg->event);
    }

    id = (UINT8)(p_msg->event >> 8);

    if (bta_sys_cb.immediate_disable) {
        if (p_msg->event == BTA_DM_API_DISABLE_EVT) {
            bta_dm_immediate_disable();
        }
        GKI_freebuf(p_msg);
        return;
    }

    if (id < BTA_ID_MAX && bta_sys_cb.reg[id] != NULL) {
        freebuf = (*bta_sys_cb.reg[id]->evt_hdlr)(p_msg);
    } else if (appl_trace_level >= 2) {
        LogMsg_1(0x501, "BTA got unregistered event id %d", id);
    }

    if (freebuf) {
        GKI_freebuf(p_msg);
    }
}

void bta_sys_timer_update(void) {
    if (bta_sys_cb.timer_in_use) {
        return;
    }
    ptim_timer_update(&bta_sys_cb.ptim_cb);
}

void bta_sys_register(UINT8 id, const tBTA_SYS_REG *p_reg) {
    bta_sys_cb.reg[id] = p_reg;
}

void bta_sys_sendmsg(void *p_msg) {
    GKI_send_msg(bta_sys_cb.task_id, p_bta_sys_cfg->mbox, p_msg);
}

void bta_sys_start_timer(TIMER_LIST_ENT *p_tle, UINT16 type, INT32 timeout) {
    ptim_start_timer(&bta_sys_cb.ptim_cb, p_tle, type, timeout);
}

void bta_sys_stop_timer(TIMER_LIST_ENT *p_tle) {
    ptim_stop_timer(&bta_sys_cb.ptim_cb, p_tle);
}

void bta_sys_disable(void) {
    int id;

    for (id = 0; id < BTA_ID_MAX; id++) {
        const tBTA_SYS_REG *p_reg = bta_sys_cb.reg[id];

        if (p_reg != NULL && p_reg->disable != NULL) {
            p_reg->disable();
        }
    }
}

void bta_sys_set_trace_level(u8 val) { appl_trace_level = val; }

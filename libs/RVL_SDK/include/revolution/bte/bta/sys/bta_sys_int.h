// Internal types of the BTA system manager (bta_sys_main.c, bta_sys_conn.c)
#ifndef BTA_SYS_INT_H
#define BTA_SYS_INT_H

#include "revolution/BTE/bta/sys/bta_sys.h"
#include "revolution/BTE/bta/sys/ptim.h"

/* system manager control block */
typedef struct {
    const tBTA_SYS_REG *reg[BTA_ID_MAX]; /* 0x00 registration structures */
    tPTIM_CB ptim_cb;                    /* 0x68 timer list */
    BOOLEAN timer_in_use;                /* 0x7C */
    UINT8 task_id;                       /* 0x7D GKI task */
    BOOLEAN immediate_disable;           /* 0x7E */
    tBTA_SYS_CONN_CBACK *rm_cback;       /* 0x80 role manager */
    tBTA_SYS_CONN_CBACK *pm_cback;       /* 0x84 power manager */
    tBTA_SYS_CONN_CBACK *compress_cback; /* 0x88 */
} tBTA_SYS_CB;                           /* size 0x8C */

extern tBTA_SYS_CB bta_sys_cb;

/* GKI resources and trace level, set by the platform */
extern tBTA_SYS_CFG *p_bta_sys_cfg;

#endif /* BTA_SYS_INT_H */

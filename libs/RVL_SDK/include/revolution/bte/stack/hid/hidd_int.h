/* HID device internal definitions. Members with a name-guess mark are named by their use. */
#ifndef HIDD_INT_H
#define HIDD_INT_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/include/bt_trace.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/btm_api.h"
#include "revolution/BTE/stack/include/btu.h"
#include "revolution/BTE/stack/include/hiddefs.h"
#include "revolution/BTE/stack/include/l2c_api.h"
#include "revolution/BTE/stack/hid/hidh_int.h"

typedef void (tHIDD_APP_CBACK)(UINT32 event, UINT32 data, UINT32 param); /* name-guess */

typedef struct
{
    BD_ADDR             host_addr;                  /* 0x000 */
    UINT8               field_0x06[2];              /* 0x006 */
    UINT8               state;                      /* 0x008 name-guess */
    UINT8               conn_tries;                 /* 0x009 name-guess */
    UINT8               field_0x0a[6];              /* 0x00A */
    tHID_CONN           conn;                       /* 0x010 */
    TIMER_LIST_ENT      idle_tle;                   /* 0x034 name-guess */
    tBTM_PM_PWR_MD      active_pm;                  /* 0x04C name-guess: set when the link gets active */
    tBTM_PM_PWR_MD      idle_pm;                    /* 0x056 name-guess: set by the idle timer */
    UINT8               field_0x60[10];             /* 0x060 */
    UINT8               curr_mode;                  /* 0x06A name-guess */
    UINT16              curr_interval;              /* 0x06C name-guess */
    BOOLEAN             pm_pending;                 /* 0x06E name-guess: waits for the mode change */
    BOOLEAN             is_idle;                    /* 0x06F name-guess: the idle timer has run */
    tBTM_PM_PWR_MD      next_pm;                    /* 0x070 name-guess: mode 0xFF when there is none */
    UINT8               field_0x7a[0x4A];           /* 0x07A */
    tHIDD_APP_CBACK     *app_cback;                 /* 0x0C4 name-guess */
    tL2CAP_CFG_INFO     l2cap_ctrl_cfg;             /* 0x0C8 */
    tL2CAP_CFG_INFO     l2cap_intr_cfg;             /* 0x104 */
    BOOLEAN             reg_flag;                   /* 0x140 */
    UINT8               trace_level;                /* 0x141 */
} tHIDD_CB;                                         /* 0x144 */

#ifdef __cplusplus
extern "C" {
#endif

extern tHIDD_CB hd_cb;

/* hidd_api.c */
extern void         HID_DevInit(void);

/* hidd_conn.c */
extern UINT8        hidd_conn_initiate(void);       /* tHID_STATUS */

/* hidd_mgmt.c */
extern void         hidd_proc_repage_timeout(TIMER_LIST_ENT *p_tle);

/* hidd_pm.c */
extern void         hidd_pm_proc_mode_change(UINT8 hci_status, UINT8 mode, UINT16 interval);
extern void         hidd_pm_inact_timeout(TIMER_LIST_ENT *p_tle);

#ifdef __cplusplus
}
#endif

#endif /* HIDD_INT_H */

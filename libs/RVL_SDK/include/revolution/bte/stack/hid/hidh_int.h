/* HID host internal definitions. The control block layout is the retail one (hh_cb is 0x404 bytes). */
#ifndef HIDH_INT_H
#define HIDH_INT_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/hidh_api.h"
#include "revolution/BTE/stack/include/l2c_api.h"

/* tHID_HOST_DEV_CTB.state */
enum
{
    HID_DEV_NO_CONN,
    HID_DEV_CONNECTED
};

/* tHID_CONN.conn_state */
enum
{
    HID_CONN_STATE_UNUSED,
    HID_CONN_STATE_CONNECTING_CTRL,
    HID_CONN_STATE_CONNECTING_INTR,
    HID_CONN_STATE_CONFIG,
    HID_CONN_STATE_CONNECTED,
    HID_CONN_STATE_DISCONNECTING,
    HID_CONN_STATE_SECURITY
};

/* tHID_CONN.conn_flags */
#define HID_CONN_FLAGS_IS_ORIG              0x01
#define HID_CONN_FLAGS_HIS_CTRL_CFG_DONE    0x02
#define HID_CONN_FLAGS_MY_CTRL_CFG_DONE     0x04
#define HID_CONN_FLAGS_HIS_INTR_CFG_DONE    0x08
#define HID_CONN_FLAGS_MY_INTR_CFG_DONE     0x10
#define HID_CONN_FLAGS_ALL_CONFIGURED       0x1E
#define HID_CONN_FLAGS_CONGESTED            0x20

/* The two L2CAP channels of a device */
typedef struct hid_conn
{
    UINT8               conn_state;                 /* 0x00 */
    UINT8               conn_flags;                 /* 0x01 */
    UINT8               ctrl_id;                    /* 0x02 */
    UINT16              ctrl_cid;                   /* 0x04 */
    UINT16              intr_cid;                   /* 0x06 */
    UINT16              rem_mtu_size;               /* 0x08 */
    UINT16              disc_reason;                /* 0x0A: reason for the close event */
    TIMER_LIST_ENT      timer_entry;                /* 0x0C */
} tHID_CONN;                                        /* 0x24 */

typedef struct per_device_ctb
{
    BOOLEAN             in_use;                     /* 0x00 */
    BD_ADDR             addr;                       /* 0x01 */
    UINT16              attr_mask;                  /* 0x08 */
    UINT8               state;                      /* 0x0A */
    UINT8               conn_substate;              /* 0x0B */
    UINT8               conn_tries;                 /* 0x0C */
    tHID_CONN           conn;                       /* 0x10 */
} tHID_HOST_DEV_CTB;                                /* 0x34 */

typedef struct host_ctb
{
    tHID_HOST_DEV_CTB       devices[HID_HOST_MAX_DEVICES];  /* 0x000 */
    tHID_HOST_DEV_CALLBACK  *callback;                      /* 0x340 */
    tL2CAP_CFG_INFO         l2cap_cfg;                      /* 0x344 */
    BOOLEAN                 sdp_busy;                       /* 0x380 */
    tHID_HOST_SDP_CALLBACK  *sdp_cback;                     /* 0x384 */
    tSDP_DISCOVERY_DB       *p_sdp_db;                      /* 0x388 */
    tHID_DEV_SDP_INFO       sdp_rec;                        /* 0x38C */
    BOOLEAN                 reg_flag;                       /* 0x400 */
    UINT8                   trace_level;                    /* 0x401 */
} tHID_HOST_CTB;                                            /* 0x404 */

#ifdef __cplusplus
extern "C" {
#endif

extern tHID_HOST_CTB hh_cb;

/* hidh_conn.c */
extern tHID_STATUS  hidh_conn_reg(void);
extern void         hidh_conn_dereg(void);
extern tHID_STATUS  hidh_conn_initiate(UINT8 dhandle);
extern tHID_STATUS  hidh_conn_disconnect(UINT8 dhandle);
extern tHID_STATUS  hidh_conn_snd_data(UINT8 dhandle, UINT8 trans_type, UINT8 param, UINT16 data,
                                       UINT8 rpt_id, BT_HDR *buf);
extern void         hidh_proc_repage_timeout(TIMER_LIST_ENT *p_tle);

#ifdef __cplusplus
}
#endif

#endif

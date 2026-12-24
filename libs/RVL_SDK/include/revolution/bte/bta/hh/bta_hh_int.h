/******************************************************************************
 *
 *  bta_hh_int.h - BTA HID host internal types, events and functions.
 *
 *  Shared by the bta_hh files only. The names follow Broadcom's file of the
 *  same name; offsets and sizes are the ones of the RVL SDK build.
 *
 ******************************************************************************/
#ifndef BTA_HH_INT_H
#define BTA_HH_INT_H

#include "revolution/BTE/bta/sys/bta_sys.h"
#include "revolution/BTE/bta/include/bta_hh_api.h"

/* state machine events; the names are those of bta_hh_evt_code() */
enum
{
    BTA_HH_API_OPEN_EVT     = BTA_SYS_EVT_START(BTA_ID_HH),
    BTA_HH_API_CLOSE_EVT,
    BTA_HH_INT_OPEN_EVT,
    BTA_HH_INT_CLOSE_EVT,
    BTA_HH_INT_DATA_EVT,
    BTA_HH_INT_CTRL_DATA,
    BTA_HH_INT_HANDSK_EVT,
    BTA_HH_SDP_CMPL_EVT,
    BTA_HH_API_WRITE_DEV_EVT,
    BTA_HH_API_GET_DSCP_EVT,
    BTA_HH_API_MAINT_DEV_EVT,
    BTA_HH_OPEN_CMPL_EVT,

    /* not handled by the state machine */
    BTA_HH_API_ENABLE_EVT,
    BTA_HH_API_DISABLE_EVT,
    BTA_HH_API_GET_ACL_Q_EVT,
    BTA_HH_DISC_CMPL_EVT
};

#define BTA_HH_INVALID_EVT          (BTA_HH_DISC_CMPL_EVT + 1)

/* the callback event of a transaction is its number counted from here */
#define BTA_HH_FST_TRANS_CB_EVT     BTA_HH_GET_RPT_EVT
#define BTA_HH_FST_BTE_TRANS_EVT    HID_TRANS_GET_REPORT

/* states of a device; the names are those of bta_hh_state_name() */
enum
{
    BTA_HH_NULL_ST,
    BTA_HH_IDLE_ST,
    BTA_HH_W4_CONN_ST,
    BTA_HH_CONN_ST
};
typedef UINT8 tBTA_HH_STATE;

/* BTA_HH_API_ENABLE_EVT */
typedef struct
{
    BT_HDR          hdr;                                    /* 0x00 */
    UINT8           sec_mask;                               /* 0x08 */
    UINT8           service_name[BTA_SERVICE_NAME_LEN + 1]; /* 0x09 */
    tBTA_HH_CBACK   *p_cback;                               /* 0x30 */
} tBTA_HH_API_ENABLE;                                       /* 0x34 */

/* BTA_HH_API_OPEN_EVT */
typedef struct
{
    BT_HDR              hdr;        /* 0x00 */
    BD_ADDR             bd_addr;    /* 0x08 */
    UINT8               sec_mask;   /* 0x0E */
    tBTA_HH_PROTO_MODE  mode;       /* 0x0F */
} tBTA_HH_API_CONN;                 /* 0x10 */

/* BTA_HH_API_WRITE_DEV_EVT */
typedef struct
{
    BT_HDR          hdr;            /* 0x00 */
    UINT8           t_type;         /* 0x08 */
    UINT8           param;          /* 0x09 */
    UINT8           rpt_id;         /* 0x0A */
    UINT16          data;           /* 0x0C */
    BT_HDR          *p_data;        /* 0x10 */
} tBTA_HH_CMD_DATA;                 /* 0x14 */

/* BTA_HH_API_MAINT_DEV_EVT; sub_event is BTA_HH_ADD_DEV_EVT or BTA_HH_RMV_DEV_EVT */
typedef struct
{
    BT_HDR              hdr;        /* 0x00 */
    BD_ADDR             bda;        /* 0x08 */
    UINT16              attr_mask;  /* 0x0E */
    UINT16              sub_event;  /* 0x10 */
    UINT8               sub_class;  /* 0x12 */
    UINT8               app_id;     /* 0x13 */
    tBTA_HH_DEV_DESCR   dscp_info;  /* 0x14 */
} tBTA_HH_MAINT_DEV;                /* 0x1C */

/* BTA_HH_INT_* events, sent by the callback registered with the HID host */
typedef struct
{
    BT_HDR          hdr;            /* 0x00 */
    UINT32          data;           /* 0x08 */
    BT_HDR          *p_data;        /* 0x0C */
} tBTA_HH_CBACK_DATA;               /* 0x10 */

/* all event data */
typedef union
{
    BT_HDR              hdr;
    tBTA_HH_API_ENABLE  api_enable;
    tBTA_HH_API_CONN    api_conn;
    tBTA_HH_CMD_DATA    api_sndcmd;
    tBTA_HH_MAINT_DEV   api_maintdev;
    tBTA_HH_CBACK_DATA  hid_cback;
    tBTA_HH_STATUS      status;     /* BTA_HH_SDP_CMPL_EVT */
} tBTA_HH_DATA;

/* control block of a device */
typedef struct
{
    tBTA_HH_DEV_DESCR   dscp_info;      /* 0x00 */
    BD_ADDR             addr;           /* 0x08 */
    UINT16              attr_mask;      /* 0x0E */
    UINT16              w4_evt;         /* 0x10: event the application waits for */
    UINT8               index;          /* 0x12: index in kdev[] */
    UINT8               sub_class;      /* 0x13 */
    UINT8               sec_mask;       /* 0x14 */
    UINT8               app_id;         /* 0x15 */
    UINT8               hid_handle;     /* 0x16 */
    BOOLEAN             vp;             /* 0x17: virtual cable unplug pending */
    BOOLEAN             in_use;         /* 0x18 */
    BOOLEAN             incoming_conn;  /* 0x19 */
    BOOLEAN             opened;         /* 0x1A */
    tBTA_HH_PROTO_MODE  mode;           /* 0x1B */
    tBTA_HH_STATE       state;          /* 0x1C */
} tBTA_HH_DEV_CB;                       /* 0x20 */

/* state of the boot keyboard report parser (unused in this build) */
typedef struct
{
    BOOLEAN         mod_key[BTA_HH_MOD_MAX_KEY];    /* 0x00 */
    BOOLEAN         num_lock;                       /* 0x04 */
    BOOLEAN         caps_lock;                      /* 0x05 */
    UINT8           last_report[8];                 /* 0x06 */
} tBTA_HH_KB_CB;                                    /* 0x0E */

/* main control block */
typedef struct
{
    tBTA_HH_KB_CB       kb_cb;                      /* 0x000 */
    tBTA_HH_DEV_CB      kdev[BTA_HH_MAX_KNOWN];     /* 0x010 */
    tBTA_HH_DEV_CB      *p_cur;                     /* 0x210: device of the running SDP request */
    UINT8               cb_index[BTA_HH_MAX_KNOWN]; /* 0x214: HID handle to index in kdev[] */
    tBTA_HH_CBACK       *p_cback;                   /* 0x224 */
    tSDP_DISCOVERY_DB   *p_disc_db;                 /* 0x228 */
    UINT8               trace_level;                /* 0x22C */
    UINT8               cnt_num;                    /* 0x22D: number of connected devices */
    BOOLEAN             w4_disable;                 /* 0x22E */
} tBTA_HH_CB;                                       /* 0x230 */

#ifdef __cplusplus
extern "C"
{
#endif

/* bta_hh_main.c */
extern tBTA_HH_CB bta_hh_cb;

extern BOOLEAN bta_hh_hdl_event(BT_HDR *p_msg);
extern void bta_hh_sm_execute(tBTA_HH_DEV_CB *p_cb, UINT16 event, tBTA_HH_DATA *p_data);

/* bta_hh_cfg.c */
extern tBTA_HH_CFG *p_bta_hh_cfg;

/* bta_hh_act.c: state machine actions */
extern void bta_hh_api_disc_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_open_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_close_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_data_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_ctrl_dat_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_handsk_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_start_sdp(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_sdp_cmpl(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_write_dev_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_get_dscp_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_maint_dev_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);
extern void bta_hh_open_cmpl_act(tBTA_HH_DEV_CB *p_cb, tBTA_HH_DATA *p_data);

/* bta_hh_act.c: events outside the state machine */
extern void bta_hh_api_enable(tBTA_HH_DATA *p_data);
extern void bta_hh_api_disable(void);
extern void bta_hh_disc_cmpl(void);
extern void bta_hh_get_acl_q_info(void);

/* bta_hh_utils.c */
extern UINT8 bta_hh_find_cb(BD_ADDR bda);
extern void bta_hh_clean_up_kdev(tBTA_HH_DEV_CB *p_cb);
extern void bta_hh_add_device_to_list(tBTA_HH_DEV_CB *p_cb, UINT8 handle,
                                      UINT16 attr_mask,
                                      tHID_DEV_DSCP_INFO *p_dscp_info,
                                      UINT8 sub_class, UINT8 app_id);
extern BOOLEAN bta_hh_tod_spt(tBTA_HH_DEV_CB *p_cb, UINT8 sub_class);
extern void bta_hh_trace_dev_db(void);

/* functions of the application (WUDHidHost.c) */
extern void bta_hh_co_data(UINT8 dev_handle, UINT8 *p_rpt, UINT16 len,
                           tBTA_HH_PROTO_MODE mode, UINT8 sub_class, UINT8 app_id);
extern void bta_hh_co_open(UINT8 dev_handle, UINT8 sub_class, UINT16 attr_mask,
                           UINT8 app_id);
extern void bta_hh_co_close(UINT8 dev_handle, UINT8 app_id);

#ifdef __cplusplus
}
#endif

#endif /* BTA_HH_INT_H */

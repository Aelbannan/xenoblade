/******************************************************************************
 *
 *  bta_dm_int.h - BTA device manager internal types, events and functions.
 *
 *  Shared by the bta_dm files only. The names follow Broadcom's file of the
 *  same name; offsets and sizes are the ones of the RVL SDK build. A member
 *  whose use is not known is called after its offset.
 *
 ******************************************************************************/
#ifndef BTA_DM_INT_H
#define BTA_DM_INT_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/bta/sys/bta_sys.h"
#include "revolution/BTE/bta/include/bta_api.h"

/* events of the device manager state machine */
enum
{
    BTA_DM_API_ENABLE_EVT       = BTA_SYS_EVT_START(BTA_ID_DM),
    BTA_DM_API_DISABLE_EVT,
    BTA_DM_API_SET_NAME_EVT,
    BTA_DM_API_SET_VISIBILITY_EVT,
    BTA_DM_API_SIG_STRENGTH_EVT,
    BTA_DM_ACL_CHANGE_EVT,
    BTA_DM_API_BOND_EVT,
    BTA_DM_API_PIN_REPLY_EVT,
    BTA_DM_API_AUTH_REPLY_EVT,
    BTA_DM_PM_BTM_STATUS_EVT,
    BTA_DM_PM_TIMER_EVT,
    BTA_DM_API_KEEP_ACL_EVT,
    BTA_DM_API_RESET_HCI_EVT,
    BTA_DM_MAX_EVT
};

/* events of the search state machine */
enum
{
    BTA_DM_API_SEARCH_EVT       = BTA_SYS_EVT_START(BTA_ID_DM_SEARCH),
    BTA_DM_API_SEARCH_CANCEL_EVT,
    BTA_DM_API_DISCOVER_EVT,
    BTA_DM_INQUIRY_CMPL_EVT,
    BTA_DM_REMT_NAME_EVT,
    BTA_DM_REMT_NAME_TOUT_EVT,  /* sent by rmt_name_timer; name-guess */
    BTA_DM_SDP_RESULT_EVT,
    BTA_DM_SEARCH_CMPL_EVT,
    BTA_DM_DISCOVERY_RESULT_EVT
};

/* states of the search state machine */
enum
{
    BTA_DM_SEARCH_IDLE,
    BTA_DM_SEARCH_ACTIVE,
    BTA_DM_SEARCH_CANCELLING,
    BTA_DM_DISCOVER_ACTIVE
};

/* values of tBTA_DM_PEER_DEVICE.conn_state */
enum
{
    BTA_DM_NOT_CONNECTED,
    BTA_DM_CONNECTED
};

/* ---- messages of the device manager ---------------------------------- */

/* BTA_DM_API_ENABLE_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    tBTA_DM_SEC_CBACK   *p_sec_cback;   /* 0x08 */
} tBTA_DM_API_ENABLE;                   /* 0x0C */

/* BTA_DM_API_SET_NAME_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    char                name[32];       /* 0x08 */
} tBTA_DM_API_SET_NAME;                 /* 0x28 */

/* BTA_DM_API_SET_VISIBILITY_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    UINT8               disc_mode;      /* 0x08 */
    UINT8               conn_mode;      /* 0x09 */
} tBTA_DM_API_SET_VISIBILITY;           /* 0x0A */

/* BTA_DM_API_SIG_STRENGTH_EVT */
typedef struct
{
    BT_HDR                  hdr;        /* 0x00 */
    tBTA_SIG_STRENGTH_MASK  mask;       /* 0x08 */
    UINT16                  period;     /* 0x0A: seconds */
    BOOLEAN                 start;      /* 0x0C */
} tBTA_DM_API_SIG_STRENGTH;             /* 0x0E */

/* BTA_DM_ACL_CHANGE_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    UINT8               field_0x08;
    UINT8               field_0x09;
    BOOLEAN             is_new;         /* 0x0A */
    BD_ADDR             bd_addr;        /* 0x0B */
} tBTA_DM_ACL_CHANGE;                   /* 0x12 */

/* BTA_DM_API_BOND_EVT */
typedef struct
{
    BT_HDR              hdr;                    /* 0x00 */
    BD_ADDR             bd_addr;                /* 0x08 */
    UINT8               pin_len;                /* 0x0E */
    UINT8               p_pin[PIN_CODE_LEN];    /* 0x0F */
} tBTA_DM_API_BOND;                             /* 0x20 */

/* BTA_DM_API_PIN_REPLY_EVT */
typedef struct
{
    BT_HDR              hdr;                    /* 0x00 */
    BD_ADDR             bd_addr;                /* 0x08 */
    BOOLEAN             accept;                 /* 0x0E */
    UINT8               pin_len;                /* 0x0F */
    UINT8               p_pin[PIN_CODE_LEN];    /* 0x10 */
} tBTA_DM_API_PIN_REPLY;                        /* 0x20 */

/* BTA_DM_API_AUTH_REPLY_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    BD_ADDR             bd_addr;        /* 0x08 */
    tBTA_SERVICE_ID     service;        /* 0x0E */
    tBTA_AUTH_RESP      response;       /* 0x0F */
} tBTA_DM_API_AUTH_REPLY;               /* 0x10 */

/* BTA_DM_PM_BTM_STATUS_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    BD_ADDR             bd_addr;        /* 0x08 */
    tBTM_PM_STATUS      status;         /* 0x0E */
    UINT16              value;          /* 0x10 */
    UINT8               hci_status;     /* 0x12 */
} tBTA_DM_PM_BTM_STATUS;                /* 0x14 */

/* BTA_DM_PM_TIMER_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    BD_ADDR             bd_addr;        /* 0x08 */
} tBTA_DM_PM_TIMER;                     /* 0x0E */

/* ---- messages of the search state machine ---------------------------- */

/* BTA_DM_API_SEARCH_EVT */
typedef struct
{
    BT_HDR                  hdr;        /* 0x00 */
    tBTA_DM_INQ             inq_params; /* 0x08 */
    tBTA_SERVICE_MASK       services;   /* 0x14 */
    tBTA_DM_SEARCH_CBACK    *p_cback;   /* 0x18 */
} tBTA_DM_API_SEARCH;                   /* 0x1C */

/* BTA_DM_API_DISCOVER_EVT */
typedef struct
{
    BT_HDR                  hdr;        /* 0x00 */
    BD_ADDR                 bd_addr;    /* 0x08 */
    tBTA_SERVICE_MASK       services;   /* 0x10 */
    tBTA_DM_SEARCH_CBACK    *p_cback;   /* 0x14 */
} tBTA_DM_API_DISCOVER;                 /* 0x18 */

/* BTA_DM_INQUIRY_CMPL_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    UINT8               num;            /* 0x08 */
} tBTA_DM_INQUIRY_CMPL;                 /* 0x0A */

/* BTA_DM_SDP_RESULT_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    UINT16              sdp_result;     /* 0x08 */
} tBTA_DM_SDP_RESULT;                   /* 0x0A */

/* BTA_DM_REMT_NAME_EVT, BTA_DM_DISCOVERY_RESULT_EVT */
typedef struct
{
    BT_HDR              hdr;            /* 0x00 */
    tBTA_DM_SEARCH      result;         /* 0x08 */
} tBTA_DM_DISC_RESULT;                  /* 0x110 */

/* all messages */
typedef union
{
    BT_HDR                      hdr;
    tBTA_DM_API_ENABLE          enable;
    tBTA_DM_API_SET_NAME        set_name;
    tBTA_DM_API_SET_VISIBILITY  set_visibility;
    tBTA_DM_API_SIG_STRENGTH    sig_strength;
    tBTA_DM_ACL_CHANGE          acl_change;
    tBTA_DM_API_BOND            bond;
    tBTA_DM_API_PIN_REPLY       pin_reply;
    tBTA_DM_API_AUTH_REPLY      auth_reply;
    tBTA_DM_PM_BTM_STATUS       pm_status;
    tBTA_DM_PM_TIMER            pm_timer;
    tBTA_DM_API_SEARCH          search;
    tBTA_DM_API_DISCOVER        discover;
    tBTA_DM_INQUIRY_CMPL        inq_cmpl;
    tBTA_DM_SDP_RESULT          sdp_event;
    tBTA_DM_DISC_RESULT         disc_result;
} tBTA_DM_MSG;                          /* 0x110 */

/* ---- control blocks -------------------------------------------------- */

/* a connected device */
typedef struct
{
    BD_ADDR             peer_bdaddr;            /* 0x00 */
    UINT8               conn_state;             /* 0x06 */
    tBTA_PREF_ROLES     pref_role;              /* 0x07 */
    UINT8               field_0x08;
    tBTA_DM_PM_ACTTION  pm_mode_attempted;      /* 0x09 */
    tBTA_DM_PM_ACTTION  pm_mode_failed;         /* 0x0A */
} tBTA_DM_PEER_DEVICE;                          /* 0x0B */

#define BTA_DM_NUM_PEER_DEVICE  7

typedef struct
{
    tBTA_DM_PEER_DEVICE peer_device[BTA_DM_NUM_PEER_DEVICE];    /* 0x00 */
    UINT8               count;                                  /* 0x4D */
} tBTA_DM_ACTIVE_LINK;                                          /* 0x4E */

/* timer that ends a power mode of a device */
typedef struct
{
    TIMER_LIST_ENT      timer;          /* 0x00 */
    BD_ADDR             peer_bdaddr;    /* 0x18 */
    BOOLEAN             in_use;         /* 0x1E */
} tBTA_PM_TIMER;                        /* 0x20 */

#define BTA_DM_NUM_PM_TIMER     3

/* control block of the device manager */
typedef struct
{
    tBTA_DM_ACTIVE_LINK     device_list;                    /* 0x00 */
    tBTA_DM_SEC_CBACK       *p_sec_cback;                   /* 0x50 */
    TIMER_LIST_ENT          signal_strength_timer;          /* 0x54 */
    tBTA_SIG_STRENGTH_MASK  signal_strength_mask;           /* 0x6C */
    UINT8                   field_0x6D[3];
    UINT16                  signal_strength_period;         /* 0x70: seconds */
    BOOLEAN                 disabling;                      /* 0x72 */
    TIMER_LIST_ENT          disable_timer;                  /* 0x74 */
    UINT8                   field_0x8C[9];
    UINT8                   pm_id;                          /* 0x95 */
    tBTA_PM_TIMER           pm_timer[BTA_DM_NUM_PM_TIMER];  /* 0x98 */
    BD_ADDR                 pin_bd_addr;                    /* 0xF8 */
    DEV_CLASS               pin_dev_class;                  /* 0xFE */
    BOOLEAN                 keep_acl;                       /* 0x101 */
} tBTA_DM_CB;                                               /* 0x104 */

/* control block of the search state machine */
typedef struct
{
    tBTA_DM_SEARCH_CBACK    *p_search_cback;    /* 0x00 */
    tBTM_INQ_INFO           *p_btm_inq_info;    /* 0x04 */
    tBTA_SERVICE_MASK       services;           /* 0x08 */
    tBTA_SERVICE_MASK       services_to_search; /* 0x0C */
    tBTA_SERVICE_MASK       services_found;     /* 0x10 */
    tSDP_DISCOVERY_DB       *p_sdp_db;          /* 0x14 */
    UINT16                  state;              /* 0x18 */
    BD_ADDR                 peer_bdaddr;        /* 0x1A */
    char                    peer_name[32];      /* 0x20 */
    TIMER_LIST_ENT          search_timer;       /* 0x40 */
    TIMER_LIST_ENT          rmt_name_timer;     /* 0x58 */
    UINT8                   service_index;      /* 0x70 */
    tBTA_DM_MSG             *p_search_queue;    /* 0x74: request to run after a cancel */
    BOOLEAN                 wait_disc;          /* 0x78 */
    BOOLEAN                 sdp_results;        /* 0x79 */
} tBTA_DM_SEARCH_CB;                            /* 0x7C */

/* a connected service */
typedef struct
{
    BD_ADDR             peer_bdaddr;    /* 0x00 */
    UINT8               id;             /* 0x06 */
    UINT8               app_id;         /* 0x07 */
    UINT8               state;          /* 0x08 */
} tBTA_DM_SRVCS;                        /* 0x09 */

#define BTA_DM_NUM_CONN_SRVS    5

typedef struct
{
    UINT8               count;                              /* 0x00 */
    tBTA_DM_SRVCS       conn_srvc[BTA_DM_NUM_CONN_SRVS];    /* 0x01 */
} tBTA_DM_CONNECTED_SRVCS;                                  /* 0x2E */

/* a service whose data is compressed; name-guess */
typedef struct
{
    BD_ADDR             bd_addr;        /* 0x00 */
    UINT8               id;             /* 0x06 */
    UINT8               app_id;         /* 0x07 */
    BOOLEAN             in_use;         /* 0x08 */
} tBTA_DM_COMPRESS_SRVCS;               /* 0x09 */

/* ---- configuration (bta_dm_cfg.c) ------------------------------------- */

typedef struct
{
    DEV_CLASS           dev_class;          /* 0x00 */
    UINT16              policy_settings;    /* 0x04 */
    UINT16              page_timeout;       /* 0x06: in 625 us */
    UINT16              link_timeout;       /* 0x08: in 625 us */
    BOOLEAN             avoid_scatter;      /* 0x0A */
} tBTA_DM_CFG;                              /* 0x0C */

/* The first entry of the tables below holds the number of entries that follow
   in its app_id. An app_id of BTA_ALL_APP_ID stands for any application. */
#define BTA_ALL_APP_ID          0xFF

typedef struct
{
    UINT8               id;
    UINT8               app_id;
    tBTA_PREF_ROLES     cfg;
} tBTA_DM_RM;

/* values of tBTA_DM_COMPRESS.cfg; name-guess */
#define BTA_DM_COMPRESS_USE     1   /* compress the data of this service */
#define BTA_DM_COMPRESS_BLOCK   2   /* do not start compression while this service is connected */

typedef struct
{
    UINT8               id;
    UINT8               app_id;
    UINT8               cfg;
} tBTA_DM_COMPRESS;

typedef struct
{
    UINT8               id;
    UINT8               app_id;
    UINT8               spec_idx;       /* index in p_bta_dm_pm_spec[] */
} tBTA_DM_PM_CFG;

typedef struct
{
    tBTA_DM_PM_ACTTION  power_mode;     /* 0x00 */
    UINT16              timeout;        /* 0x02: in ms */
} tBTA_DM_PM_ACTN;                      /* 0x04 */

typedef struct
{
    UINT8               allow_mask;                         /* 0x00 */
    tBTA_DM_PM_ACTN     actn_tbl[BTA_DM_PM_NUM_EVTS][2];    /* 0x02 */
} tBTA_DM_PM_SPEC;                                          /* 0x4A */

/* indices in p_bta_dm_pm_md[] */
#define BTA_DM_PM_SNIFF_IDX     0
#define BTA_DM_PM_PARK_IDX      1

#ifdef __cplusplus
extern "C"
{
#endif

extern const tBTA_DM_CFG bta_dm_cfg;
extern tBTA_DM_RM *p_bta_dm_rm_cfg;
extern tBTA_DM_COMPRESS *p_bta_dm_compress_cfg;
extern tBTA_DM_COMPRESS_SRVCS bta_dm_compress_srvcs[5];

/* wbt_ext.c */
extern BOOLEAN WBT_ExtCreateRecord(void);
extern tBTA_DM_PM_CFG *p_bta_dm_pm_cfg;
extern tBTA_DM_PM_SPEC *p_bta_dm_pm_spec;
extern tBTM_PM_PWR_MD *p_bta_dm_pm_md;

/* bta_dm_main.c */
extern tBTA_DM_CB bta_dm_cb;
extern tBTA_DM_SEARCH_CB bta_dm_search_cb;

extern BOOLEAN bta_dm_sm_execute(BT_HDR *p_msg);
extern BOOLEAN bta_dm_search_sm_execute(BT_HDR *p_msg);

/* bta_dm_act.c */
extern const UINT32 bta_service_id_to_btm_srv_id_lkup_tbl[];
extern const UINT16 bta_service_id_to_uuid_lkup_tbl[];
extern const tBTM_APPL_INFO bta_security;

extern void bta_dm_enable(tBTA_DM_MSG *p_data);
extern void bta_dm_disable(tBTA_DM_MSG *p_data);
extern void bta_dm_set_dev_name(tBTA_DM_MSG *p_data);
extern void bta_dm_set_visibility(tBTA_DM_MSG *p_data);
extern void bta_dm_bond(tBTA_DM_MSG *p_data);
extern void bta_dm_pin_reply(tBTA_DM_MSG *p_data);
extern void bta_dm_auth_reply(tBTA_DM_MSG *p_data);
extern void bta_dm_signal_strength(tBTA_DM_MSG *p_data);
extern void bta_dm_acl_change(tBTA_DM_MSG *p_data);
extern void bta_dm_keep_acl(tBTA_DM_MSG *p_data);
extern void bta_dm_send_hci_reset(tBTA_DM_MSG *p_data);
extern void bta_dm_immediate_disable(void);

extern void bta_dm_search_start(tBTA_DM_MSG *p_data);
extern void bta_dm_search_cancel(tBTA_DM_MSG *p_data);
extern void bta_dm_discover(tBTA_DM_MSG *p_data);
extern void bta_dm_inq_cmpl(tBTA_DM_MSG *p_data);
extern void bta_dm_rmt_name(tBTA_DM_MSG *p_data);
extern void bta_dm_disc_rmt_name(tBTA_DM_MSG *p_data);
extern void bta_dm_sdp_result(tBTA_DM_MSG *p_data);
extern void bta_dm_search_cmpl(tBTA_DM_MSG *p_data);
extern void bta_dm_free_sdp_db(tBTA_DM_MSG *p_data);
extern void bta_dm_disc_result(tBTA_DM_MSG *p_data);
extern void bta_dm_search_result(tBTA_DM_MSG *p_data);
extern void bta_dm_queue_search(tBTA_DM_MSG *p_data);
extern void bta_dm_queue_disc(tBTA_DM_MSG *p_data);
extern void bta_dm_search_clear_queue(tBTA_DM_MSG *p_data);
extern void bta_dm_search_cancel_cmpl(tBTA_DM_MSG *p_data);
extern void bta_dm_search_cancel_notify(tBTA_DM_MSG *p_data);
extern void bta_dm_search_cancel_transac_cmpl(tBTA_DM_MSG *p_data);
extern void bta_dm_cancel_rmt_name(tBTA_DM_MSG *p_data);

/* bta_dm_pm.c */
extern tBTA_DM_CONNECTED_SRVCS bta_dm_conn_srvcs;

extern void bta_dm_init_pm(void);
extern void bta_dm_disable_pm(void);
extern void bta_dm_pm_timer(tBTA_DM_MSG *p_data);
extern void bta_dm_pm_btm_status(tBTA_DM_MSG *p_data);

/* function of the application (WUDHidHost.c) */
extern BOOLEAN bta_dm_co_get_compress_memory(tBTA_SYS_ID id, UINT8 **pp_memory,
                                             UINT32 *p_memory_size);

#ifdef __cplusplus
}
#endif

#endif /* BTA_DM_INT_H */

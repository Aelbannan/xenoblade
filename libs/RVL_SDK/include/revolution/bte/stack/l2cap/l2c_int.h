/* L2CAP internal definitions. Member names follow the Bluetooth stack's l2c_int.h where the use
 * is the same. */
#ifndef L2C_INT_H
#define L2C_INT_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/l2c_api.h"
#include "revolution/BTE/stack/include/l2cdefs.h"
#include "revolution/BTE/stack/include/btm_api.h"

#define L2CAP_MAX_CHANNELS          10
#define L2CAP_MAX_CLIENTS           8

#define L2CAP_MIN_MTU               0x30

/* Timeouts, in seconds */
#define L2CAP_LINK_ROLE_SWITCH_TOUT 10
#define L2CAP_LINK_CONNECT_TOUT     60
#define L2CAP_LINK_DISCONNECT_TOUT  30
#define L2CAP_CHNL_CONNECT_TOUT     60
#define L2CAP_CHNL_CFG_TOUT         30
#define L2CAP_CHNL_EXT_CONNECT_TOUT 120

/* Channel states */
typedef enum
{
    CST_CLOSED,
    CST_ORIG_W4_SEC_COMP,
    CST_TERM_W4_SEC_COMP,
    CST_W4_L2CAP_CONNECT_RSP,
    CST_W4_L2CA_CONNECT_RSP,
    CST_CONFIG,
    CST_OPEN,
    CST_W4_L2CAP_DISCONNECT_RSP,
    CST_W4_L2CA_DISCONNECT_RSP
} tL2C_CHNL_STATE;

/* Link states */
typedef enum
{
    LST_DISCONNECTED,
    LST_CONNECT_HOLDING,
    LST_CONNECTING_WAIT_SWITCH,
    LST_CONNECTING,
    LST_CONNECTED,
    LST_DISCONNECTING
} tL2C_LINK_STATE;

/* Events of the channel state machine */
#define L2CEVT_LP_CONNECT_CFM           0
#define L2CEVT_LP_CONNECT_CFM_NEG       1
#define L2CEVT_LP_DISCONNECT_IND        3
#define L2CEVT_LP_QOS_VIOLATION_IND     6
#define L2CEVT_SEC_COMP                 7
#define L2CEVT_SEC_COMP_NEG             8
#define L2CEVT_L2CAP_CONNECT_REQ        10
#define L2CEVT_L2CAP_CONNECT_RSP        11
#define L2CEVT_L2CAP_CONNECT_RSP_PND    12
#define L2CEVT_L2CAP_CONNECT_RSP_NEG    13
#define L2CEVT_L2CAP_CONFIG_REQ         14
#define L2CEVT_L2CAP_CONFIG_RSP         15
#define L2CEVT_L2CAP_CONFIG_RSP_NEG     16
#define L2CEVT_L2CAP_DISCONNECT_REQ     17
#define L2CEVT_L2CAP_DISCONNECT_RSP     18
#define L2CEVT_L2CAP_DATA               19
#define L2CEVT_L2CA_CONNECT_REQ         20
#define L2CEVT_L2CA_CONNECT_RSP         21
#define L2CEVT_L2CA_CONNECT_RSP_NEG     22
#define L2CEVT_L2CA_CONFIG_REQ          23
#define L2CEVT_L2CA_CONFIG_RSP          24
#define L2CEVT_L2CA_CONFIG_RSP_NEG      25
#define L2CEVT_L2CA_DISCONNECT_REQ      26
#define L2CEVT_L2CA_DISCONNECT_RSP      27
#define L2CEVT_L2CA_DATA_WRITE          29
#define L2CEVT_TIMEOUT                  30
#define L2CEVT_SEC_RE_SEND_CMD          31
#define L2CEVT_ACK_TIMEOUT              32

/* Bits of tL2C_CCB.config_done */
#define OB_CFG_DONE                     0x01    /* our request was answered */
#define IB_CFG_DONE                     0x02    /* the peer's request was answered */

struct t_l2c_linkcb;

/* Registration control block, one per registered PSM */
typedef struct
{
    BOOLEAN             in_use;                     /* 0x00 */
    UINT16              psm;                        /* 0x02 */
    tL2CAP_APPL_INFO    api;                        /* 0x04 */
} tL2C_RCB;                                         /* 0x2C */

/* Channel control block */
typedef struct t_l2c_ccb
{
    BOOLEAN             in_use;                     /* 0x00 */
    tL2C_CHNL_STATE     chnl_state;                 /* 0x04 */
    struct t_l2c_ccb    *p_next_ccb;                /* 0x08 */
    struct t_l2c_ccb    *p_prev_ccb;                /* 0x0C */
    struct t_l2c_linkcb *p_lcb;                     /* 0x10 */
    UINT16              local_cid;                  /* 0x14 */
    UINT16              remote_cid;                 /* 0x16 */
    TIMER_LIST_ENT      timer_entry;                /* 0x18 */
    tL2C_RCB            *p_rcb;                     /* 0x30 */
    UINT8               config_done;                /* 0x34 */
    UINT8               local_id;                   /* 0x35 */
    UINT8               remote_id;                  /* 0x36 */
    BOOLEAN             rtry_flag;                  /* 0x37: name-guess, cleared once security is retried */
    UINT16              in_mtu;                     /* 0x38 */
    UINT16              out_mtu;                    /* 0x3A */
    UINT16              our_flush_to;               /* 0x3C */
    FLOW_SPEC           peer_cfg_qos;               /* 0x40 */
    FLOW_SPEC           our_cfg_qos;                /* 0x58 */
    BUFFER_Q            xmit_hold_q;                /* 0x70 */
} tL2C_CCB;                                         /* 0x7C */

/* Link control block, one per ACL link */
typedef struct t_l2c_linkcb
{
    BOOLEAN             in_use;                     /* 0x00 */
    tL2C_LINK_STATE     link_state;                 /* 0x04 */
    tL2C_CCB            *p_first_ccb;               /* 0x08 */
    tL2C_CCB            *p_last_ccb;                /* 0x0C */
    TIMER_LIST_ENT      timer_entry;                /* 0x10 */
    UINT16              handle;                     /* 0x28 */
    BD_ADDR             remote_bd_addr;             /* 0x2A */
    UINT8               link_role;                  /* 0x30 */
    UINT8               id;                         /* 0x31 */
    UINT16              link_flush_tout;            /* 0x32 */
    UINT16              link_xmit_quota;            /* 0x34 */
    UINT16              link_xmit_window;           /* 0x36: "XmitWindow" in the trace, name-guess */
    UINT16              sent_not_acked;             /* 0x38 */
    UINT16              congestion_start;           /* 0x3A: name-guess, "Congestion Start" in the trace */
    UINT16              congestion_end;             /* 0x3C: name-guess, "End" in the trace */
    UINT16              congestion_discard;         /* 0x3E: name-guess, "Discard" in the trace */
    BOOLEAN             partial_segment_being_sent; /* 0x40 */
    BOOLEAN             is_congested;               /* 0x41: name-guess */
    BUFFER_Q            link_xmit_data_q;           /* 0x44 */
    BT_HDR              *p_hcit_rcv_acl;            /* 0x50 */
    tL2CA_ECHO_RSP_CB   *p_echo_rsp_cb;             /* 0x54 */
    UINT16              idle_timeout;               /* 0x58 */
    UINT8               acl_priority;               /* 0x5A */
} tL2C_LCB;                                         /* 0x5C */

/* The L2CAP control block */
typedef struct
{
    UINT8               l2cap_trace_level;              /* 0x000 */
    UINT8               desire_role;                    /* 0x001 */
    UINT16              num_lm_acl_bufs;                /* 0x002 */
    UINT16              controller_xmit_window;         /* 0x004 */
    tL2C_LCB            lcb_pool[MAX_L2CAP_LINKS];      /* 0x008 */
    tL2C_CCB            ccb_pool[L2CAP_MAX_CHANNELS];   /* 0x178 */
    tL2C_RCB            rcb_pool[L2CAP_MAX_CLIENTS];    /* 0x650 */
    tL2C_CCB            *p_free_ccb_first;              /* 0x7B0 */
    tL2C_CCB            *p_free_ccb_last;               /* 0x7B4 */
    UINT16              num_links_active;               /* 0x7B8 */
    UINT16              idle_timeout;                   /* 0x7BA */
    tL2C_LCB            *p_cur_hcit_lcb;                /* 0x7BC */
    BUFFER_Q            rcv_hold_q;                     /* 0x7C0 */
    TIMER_LIST_ENT      rcv_hold_tle;                   /* 0x7CC */
    UINT32              field_0x7E4;                    /* 0x7E4: never accessed */
} tL2C_CB;                                              /* 0x7E8 */

/* What the link layer and the signalling parser tell the channel state machine */
typedef struct
{
    BD_ADDR             bd_addr;                    /* 0x00 */
    UINT8               status;                     /* 0x06 */
    UINT16              psm;                        /* 0x08 */
    UINT16              l2cap_result;               /* 0x0A */
    UINT16              l2cap_status;               /* 0x0C */
    UINT16              remote_cid;                 /* 0x0E */
} tL2C_CONN_INFO;                                   /* 0x10 */

#ifdef __cplusplus
extern "C" {
#endif

extern tL2C_CB l2cb;

/* l2c_main.c */
extern void     l2c_init(void);
extern void     l2c_process_timeout(TIMER_LIST_ENT *p_tle);
extern void     l2c_rcv_acl_data(BT_HDR *p_msg);
extern void     l2c_process_held_packets(BOOLEAN timed_out);

/* l2c_csm.c */
extern void     l2c_csm_execute(tL2C_CCB *p_ccb, UINT16 event, void *p_data);

/* l2c_utils.c */
extern tL2C_LCB *l2cu_allocate_lcb(BD_ADDR p_bd_addr);
extern void     l2cu_release_lcb(tL2C_LCB *p_lcb);
extern tL2C_LCB *l2cu_find_lcb_by_bd_addr(BD_ADDR p_bd_addr);
extern tL2C_LCB *l2cu_find_lcb_by_handle(UINT16 handle);
extern tL2C_LCB *l2cu_find_lcb_by_state(tL2C_LINK_STATE state);
extern BOOLEAN  l2cu_lcb_disconnecting(void);
extern UINT8    l2cu_get_conn_role(void);
extern BOOLEAN  l2cu_create_conn(tL2C_LCB *p_lcb);
extern BOOLEAN  l2cu_create_conn_after_switch(tL2C_LCB *p_lcb);
extern void     l2cu_device_reset(void);

extern tL2C_CCB *l2cu_allocate_ccb(tL2C_LCB *p_lcb);
extern void     l2cu_release_ccb(tL2C_CCB *p_ccb);
extern tL2C_CCB *l2cu_find_ccb_by_cid(tL2C_LCB *p_lcb, UINT16 local_cid);

extern tL2C_RCB *l2cu_allocate_rcb(UINT16 psm);
extern void     l2cu_release_rcb(tL2C_RCB *p_rcb);
extern tL2C_RCB *l2cu_find_rcb_by_psm(UINT16 psm);

extern BT_HDR   *l2cu_build_header(UINT16 handle, UINT16 len, UINT8 cmd, UINT8 id);
extern void     l2cu_send_peer_cmd_reject(tL2C_LCB *p_lcb, UINT16 reason, UINT8 rem_id, UINT16 p1, UINT16 p2);
extern void     l2cu_send_peer_connect_req(tL2C_CCB *p_ccb);
extern void     l2cu_send_peer_connect_rsp(tL2C_CCB *p_ccb, UINT16 result, UINT16 status);
extern void     l2cu_reject_connection(tL2C_LCB *p_lcb, UINT16 remote_cid, UINT8 rem_id, UINT16 result);
extern void     l2cu_send_peer_config_req(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);
extern void     l2cu_send_peer_config_rsp(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);
extern void     l2cu_send_peer_config_rej(tL2C_CCB *p_ccb, UINT8 *p_data, UINT16 data_len, UINT16 rej_len);
extern void     l2cu_send_peer_disc_req(tL2C_CCB *p_ccb);
extern void     l2cu_send_peer_disc_rsp(tL2C_LCB *p_lcb, UINT8 remote_id, UINT16 local_cid, UINT16 remote_cid);
extern void     l2cu_send_peer_echo_req(tL2C_LCB *p_lcb, UINT8 *p_data, UINT16 data_len);
extern void     l2cu_send_peer_echo_rsp(tL2C_LCB *p_lcb, UINT8 id, UINT8 *p_data, UINT16 data_len);
extern void     l2cu_send_peer_info_rsp(tL2C_LCB *p_lcb, UINT8 remote_id, UINT16 info_type);

extern BOOLEAN  l2cu_process_peer_cfg_req(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);
extern void     l2cu_process_peer_cfg_rsp(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);
extern void     l2cu_process_our_cfg_req(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);
extern void     l2cu_process_our_cfg_rsp(tL2C_CCB *p_ccb, tL2CAP_CFG_INFO *p_cfg);

/* l2c_link.c */
extern void     l2c_link_hci_conn_req(BD_ADDR bd_addr);
extern BOOLEAN  l2c_link_hci_conn_comp(UINT8 status, UINT16 handle, BD_ADDR p_bda);
extern BOOLEAN  l2c_link_hci_disc_comp(UINT16 handle, UINT8 reason);
extern BOOLEAN  l2c_link_hci_qos_violation(UINT16 handle);
extern void     l2c_link_sec_comp(BD_ADDR p_bda, void *p_ref_data, UINT8 status);
extern void     l2c_link_timeout(tL2C_LCB *p_lcb);
extern void     l2c_link_check_send_pkts(tL2C_LCB *p_lcb, tL2C_CCB *p_ccb, BT_HDR *p_buf);
extern void     l2c_link_adjust_allocation(void);
extern void     l2c_link_process_num_completed_pkts(UINT8 *p);
extern void     l2c_link_processs_num_bufs(UINT16 num_lm_acl_bufs);
extern void     l2c_link_role_changed(BD_ADDR bd_addr, UINT8 new_role);
extern void     l2c_link_role_change_failed(void);
extern void     l2c_link_segments_xmitted(BT_HDR *p_msg);
/* Reassembly of a packet that arrives in several ACL buffers */
extern BT_HDR   *l2cap_link_chk_pkt_start(BT_HDR *p_buf);
extern BOOLEAN  l2cap_link_chk_pkt_end(void);
extern void     l2c_pin_code_request(BD_ADDR bd_addr);

#ifdef __cplusplus
}
#endif

#endif

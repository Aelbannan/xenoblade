#ifndef SDP_INT_H
#define SDP_INT_H

/* Definitions the SDP modules share (Bluetooth stack, service discovery) */

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/include/bt_trace.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/bt_types.h"
#include "revolution/BTE/stack/include/sdpdefs.h"
#include "revolution/BTE/stack/include/sdp_api.h"
#include "revolution/BTE/stack/include/l2c_api.h"
#include "revolution/BTE/stack/include/btu.h"

/* Continuation state: longest one accepted, and the length of ours */
#define SDP_MAX_CONTINUATION_LEN        16
#define SDP_CONTINUATION_LEN            2

/* Timeout of a request and of an idle server connection, in seconds */
#define SDP_INACT_TIMEOUT               30

/* PDU ids */
#define SDP_PDU_ERROR_RESPONSE          0x01
#define SDP_PDU_SERVICE_SEARCH_REQ      0x02
#define SDP_PDU_SERVICE_SEARCH_RSP      0x03
#define SDP_PDU_SERVICE_ATTR_REQ        0x04
#define SDP_PDU_SERVICE_ATTR_RSP        0x05
#define SDP_PDU_SERVICE_SEARCH_ATTR_REQ 0x06
#define SDP_PDU_SERVICE_SEARCH_ATTR_RSP 0x07

/* Longest sequences taken from a request */
#define MAX_UUIDS_PER_SEQ               16
#define MAX_ATTR_PER_SEQ                16

/* Deepest nesting of attribute sequences */
#define MAX_NEST_LEVELS                 5

typedef struct {
    UINT16 len;                                     /* 0x00 */
    UINT8 value[MAX_UUID_SIZE];                     /* 0x02 */
} tUID_ENT;                                         /* 0x12 */

typedef struct {
    UINT16 num_uids;                                /* 0x00 */
    tUID_ENT uuid_entry[MAX_UUIDS_PER_SEQ];         /* 0x02 */
} tSDP_UUID_SEQ;

typedef struct {
    UINT16 start;                                   /* 0x00 */
    UINT16 end;                                     /* 0x02 */
} tATT_ENT;

typedef struct {
    UINT16 num_attr;                                /* 0x00 */
    tATT_ENT attr_entry[MAX_ATTR_PER_SEQ];          /* 0x02 */
} tSDP_ATTR_SEQ;

/* One attribute of a local record */
typedef struct {
    UINT32 len;                                     /* 0x00 */
    UINT8 *value_ptr;                               /* 0x04 */
    UINT16 id;                                      /* 0x08 */
    UINT8 type;                                     /* 0x0a */
} tSDP_ATTRIBUTE;                                   /* 0x0c */

typedef struct {
    UINT32 record_handle;                           /* 0x000 */
    UINT32 free_pad_ptr;                            /* 0x004 used bytes of attr_pad */
    UINT16 num_attributes;                          /* 0x008 */
    tSDP_ATTRIBUTE attribute[SDP_MAX_REC_ATTR];     /* 0x00c */
    UINT8 attr_pad[SDP_MAX_PAD_LEN];                /* 0x138 */
} tSDP_RECORD;                                      /* 0x298 */

/* The local records */
typedef struct {
    UINT32 di_primary_handle;                       /* 0x00 device id record */
    BOOLEAN brcm_di_registered;                     /* 0x04 */
    UINT16 num_records;                             /* 0x06 */
    tSDP_RECORD record[SDP_MAX_RECORDS];            /* 0x08 */
} tSDP_DB;                                          /* 0x33e8 */

/* States of a discovery */
enum {
    SDP_DISC_WAIT_CONN,
    SDP_DISC_WAIT_HANDLES,
    SDP_DISC_WAIT_ATTR,
    SDP_DISC_WAIT_SEARCH_ATTR
};

/* Connection control block */
typedef struct {
#define SDP_STATE_IDLE          0
#define SDP_STATE_CONN_SETUP    1
#define SDP_STATE_CFG_SETUP     2
#define SDP_STATE_CONNECTED     3
    UINT8 con_state;                                /* 0x000 */

#define SDP_FLAGS_IS_ORIG       0x01
#define SDP_FLAGS_HIS_CFG_DONE  0x02
#define SDP_FLAGS_MY_CFG_DONE   0x04
    UINT8 con_flags;                                /* 0x001 */

    BD_ADDR device_address;                         /* 0x002 */
    TIMER_LIST_ENT timer_entry;                     /* 0x008 */
    UINT16 rem_mtu_size;                            /* 0x020 */
    UINT16 connection_id;                           /* 0x022 */
    UINT16 list_len;                                /* 0x024 bytes in rsp_list */
    UINT8 rsp_list[SDP_MAX_LIST_BYTE_COUNT];        /* 0x026 */

    tSDP_DISCOVERY_DB *p_db;                        /* 0x410 */
    tSDP_DISC_CMPL_CB *p_cb;                        /* 0x414 */
    UINT32 handles[SDP_MAX_DISC_SERVER_RECS];       /* 0x418 */
    UINT16 num_handles;                             /* 0x46c */
    UINT16 cur_handle;                              /* 0x46e */
    UINT16 transaction_id;                          /* 0x470 */
    UINT16 disconnect_reason;                       /* 0x472 */
    UINT8 disc_state;                               /* 0x474 */
    BOOLEAN is_attr_search;                         /* 0x475 */

    UINT16 cont_offset;                             /* 0x476 of the server */
} tCONN_CB;                                         /* 0x478 */

typedef struct {
    tL2CAP_CFG_INFO l2cap_my_cfg;                   /* 0x0000 */
    tCONN_CB ccb[SDP_MAX_CONNECTIONS];              /* 0x003c */
    tSDP_DB server_db;                              /* 0x121c */
    tL2CAP_APPL_INFO reg_info;                      /* 0x4604 */
    UINT16 max_attr_list_size;                      /* 0x462c */
    UINT16 max_recs_per_search;                     /* 0x462e */
    UINT8 trace_level;                              /* 0x4630 */
} tSDP_CB;                                          /* 0x4634 */

#ifdef __cplusplus
extern "C" {
#endif

extern tSDP_CB sdp_cb;

/* sdp_main.c */
void sdp_init(void);
void sdp_disconnect(tCONN_CB *p_ccb, UINT16 reason);
tCONN_CB *sdp_conn_originate(BD_ADDR bd_addr);
void sdp_conn_timeout(tCONN_CB *p_ccb);

/* sdp_utils.c */
tCONN_CB *sdpu_find_ccb_by_cid(UINT16 cid);
tCONN_CB *sdpu_allocate_ccb(void);
void sdpu_release_ccb(tCONN_CB *p_ccb);
UINT8 *sdpu_build_attrib_seq(UINT8 *p_out, UINT16 *p_attr, UINT16 num_attrs);
UINT8 *sdpu_build_attrib_entry(UINT8 *p_out, tSDP_ATTRIBUTE *p_attr);
void sdpu_build_n_send_error(tCONN_CB *p_ccb, UINT16 trans_num, UINT16 error_code,
                             char *p_error_text);
UINT8 *sdpu_extract_uid_seq(UINT8 *p, UINT16 param_len, tSDP_UUID_SEQ *p_seq);
UINT8 *sdpu_extract_attr_seq(UINT8 *p, UINT16 param_len, tSDP_ATTR_SEQ *p_seq);
UINT8 *sdpu_get_len_from_type(UINT8 *p, UINT8 type, UINT32 *p_len);
BOOLEAN sdpu_is_base_uuid(UINT8 *p_uuid);
BOOLEAN sdpu_compare_uuid_arrays(UINT8 *p_uuid1, UINT32 len1, UINT8 *p_uuid2, UINT16 len2);
BOOLEAN sdpu_compare_uuid_with_attr(tBT_UUID *p_btuuid, tSDP_DISC_ATTR *p_attr);
void sdpu_sort_attr_list(UINT16 num_attr, tSDP_DISCOVERY_DB *p_db);

/* sdp_db.c */
tSDP_RECORD *sdp_db_service_search(tSDP_RECORD *p_rec, tSDP_UUID_SEQ *p_seq);
tSDP_RECORD *sdp_db_find_record(UINT32 handle);
tSDP_ATTRIBUTE *sdp_db_find_attr_in_rec(tSDP_RECORD *p_rec, UINT16 start_attr, UINT16 end_attr);

/* sdp_server.c */
void sdp_server_handle_client_req(tCONN_CB *p_ccb, BT_HDR *p_msg);

/* sdp_discovery.c */
void sdp_disc_connected(tCONN_CB *p_ccb);
void sdp_disc_server_rsp(tCONN_CB *p_ccb, BT_HDR *p_msg);

#ifdef __cplusplus
}
#endif

#endif

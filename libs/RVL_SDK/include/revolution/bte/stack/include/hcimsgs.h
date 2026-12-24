#ifndef HCIMSGS_H
#define HCIMSGS_H

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/stack/include/bt_types.h"

/* Builders of the HCI commands (hcicmds.c). The commands that take a buffer send that buffer. */

#define HCIC_PREAMBLE_SIZE 3    /* opcode and parameter length */

#define HCI_MAX_NUM_OF_LINK_KEYS_PER_CMMD 11

/* Parameter sizes */
#define HCIC_PARAM_SIZE_INQUIRY                  5
#define HCIC_PARAM_SIZE_INQ_CANCEL               0
#define HCIC_PARAM_SIZE_PER_INQ_MODE             9
#define HCIC_PARAM_SIZE_CREATE_CONN              13
#define HCIC_PARAM_SIZE_DISCONNECT               3
#define HCIC_PARAM_SIZE_ADD_SCO_CONN             4
#define HCIC_PARAM_SIZE_ACCEPT_CONN              7
#define HCIC_PARAM_SIZE_REJECT_CONN              7
#define HCIC_PARAM_SIZE_LINK_KEY_REQ_REPLY       22
#define HCIC_PARAM_SIZE_LINK_KEY_NEG_REPLY       6
#define HCIC_PARAM_SIZE_PIN_CODE_REQ_REPLY       23
#define HCIC_PARAM_SIZE_PIN_CODE_NEG_REPLY       6
#define HCIC_PARAM_SIZE_CHANGE_CONN_TYPE         4
#define HCIC_PARAM_SIZE_AUTH_REQUEST             2
#define HCIC_PARAM_SIZE_SET_CONN_ENCRYPT         3
#define HCIC_PARAM_SIZE_RMT_NAME_REQ             10
#define HCIC_PARAM_SIZE_RMT_NAME_REQ_CANCEL      6
#define HCIC_PARAM_SIZE_RMT_FEATURES_REQ         2
#define HCIC_PARAM_SIZE_RMT_VER_REQ              2
#define HCIC_PARAM_SIZE_READ_RMT_CLK_OFFSET      2
#define HCIC_PARAM_SIZE_SETUP_ESCO               17
#define HCIC_PARAM_SIZE_ACCEPT_ESCO              21
#define HCIC_PARAM_SIZE_REJECT_ESCO              7
#define HCIC_PARAM_SIZE_HOLD_MODE                6
#define HCIC_PARAM_SIZE_SNIFF_MODE               10
#define HCIC_PARAM_SIZE_EXIT_SNIFF_MODE          2
#define HCIC_PARAM_SIZE_PARK_MODE                6
#define HCIC_PARAM_SIZE_EXIT_PARK_MODE           2
#define HCIC_PARAM_SIZE_SWITCH_ROLE              7
#define HCIC_PARAM_SIZE_WRITE_POLICY_SET         4
#define HCIC_PARAM_SIZE_RESET                    0
#define HCIC_PARAM_SIZE_WRITE_PARAM1             1
#define HCIC_PARAM_SIZE_READ_STORED_KEY          7
#define HCIC_PARAM_SIZE_DELETE_STORED_KEY        7
#define HCIC_PARAM_SIZE_CHANGE_NAME              248
#define HCIC_PARAM_SIZE_WRITE_PARAM2             2
#define HCIC_PARAM_SIZE_WRITE_PAGESCAN_CFG       4
#define HCIC_PARAM_SIZE_WRITE_INQSCAN_CFG        4
#define HCIC_PARAM_SIZE_WRITE_PARAM3             3
#define HCIC_PARAM_SIZE_WRITE_AUTO_FLUSH_TOUT    4
#define HCIC_PARAM_SIZE_SET_HOST_BUF_SIZE        7
#define HCIC_PARAM_SIZE_WRITE_LINK_SUPER_TOUT    4
#define HCIC_PARAM_SIZE_READ_CMD                 0
#define HCIC_PARAM_SIZE_CMD_HANDLE               2
#define HCIC_PARAM_SIZE_SET_AFH_CHANNELS         10

#ifdef __cplusplus
extern "C" {
#endif

extern BOOLEAN btsnd_hcic_inquiry(const LAP inq_lap, UINT8 duration, UINT8 response_cnt);
extern BOOLEAN btsnd_hcic_inq_cancel(void);
extern BOOLEAN btsnd_hcic_per_inq_mode(UINT16 max_period, UINT16 min_period, const LAP inq_lap,
                                       UINT8 duration, UINT8 response_cnt);
extern BOOLEAN btsnd_hcic_create_conn(BD_ADDR dest, UINT16 packet_types, UINT8 page_scan_rep_mode,
                                      UINT8 page_scan_mode, UINT16 clock_offset, UINT8 allow_switch);
extern BOOLEAN btsnd_hcic_disconnect(UINT16 handle, UINT8 reason);
extern BOOLEAN btsnd_hcic_add_SCO_conn(UINT16 handle, UINT16 packet_types);
extern void btsnd_hcic_accept_conn(BT_HDR *p, BD_ADDR dest, UINT8 role);
extern void btsnd_hcic_reject_conn(BT_HDR *p, BD_ADDR dest, UINT8 reason);
extern BOOLEAN btsnd_hcic_link_key_req_reply(BD_ADDR bd_addr, LINK_KEY link_key);
extern BOOLEAN btsnd_hcic_link_key_neg_reply(BD_ADDR bd_addr);
extern BOOLEAN btsnd_hcic_pin_code_req_reply(BD_ADDR bd_addr, UINT8 pin_code_len, PIN_CODE pin_code);
extern BOOLEAN btsnd_hcic_pin_code_neg_reply(BD_ADDR bd_addr);
extern BOOLEAN btsnd_hcic_change_conn_type(UINT16 handle, UINT16 packet_types);
extern BOOLEAN btsnd_hcic_auth_request(UINT16 handle);
extern BOOLEAN btsnd_hcic_set_conn_encrypt(UINT16 handle, BOOLEAN enable);
extern BOOLEAN btsnd_hcic_rmt_name_req(BD_ADDR bd_addr, UINT8 page_scan_rep_mode, UINT8 page_scan_mode,
                                       UINT16 clock_offset);
extern BOOLEAN btsnd_hcic_rmt_name_req_cancel(BD_ADDR bd_addr);
extern BOOLEAN btsnd_hcic_rmt_features_req(UINT16 handle);
extern BOOLEAN btsnd_hcic_rmt_ver_req(UINT16 handle);
extern BOOLEAN btsnd_hcic_read_rmt_clk_offset(UINT16 handle);
extern BOOLEAN btsnd_hcic_setup_esco_conn(UINT16 handle, UINT32 tx_bw, UINT32 rx_bw,
                                          UINT16 max_latency, UINT16 voice, UINT8 retrans_effort,
                                          UINT16 packet_types);
extern void btsnd_hcic_accept_esco_conn(BT_HDR *p, BD_ADDR bd_addr, UINT32 tx_bw, UINT32 rx_bw,
                                        UINT16 max_latency, UINT16 content_fmt, UINT8 retrans_effort,
                                        UINT16 packet_types);
extern void btsnd_hcic_reject_esco_conn(BT_HDR *p, BD_ADDR bd_addr, UINT8 reason);
extern BOOLEAN btsnd_hcic_hold_mode(BT_HDR *p, UINT16 handle, UINT16 max_hold_period,
                                    UINT16 min_hold_period);
extern BOOLEAN btsnd_hcic_sniff_mode(BT_HDR *p, UINT16 handle, UINT16 max_sniff_period,
                                     UINT16 min_sniff_period, UINT16 sniff_attempt,
                                     UINT16 sniff_timeout);
extern BOOLEAN btsnd_hcic_exit_sniff_mode(BT_HDR *p, UINT16 handle);
extern BOOLEAN btsnd_hcic_park_mode(BT_HDR *p, UINT16 handle, UINT16 beacon_max_interval,
                                    UINT16 beacon_min_interval);
extern BOOLEAN btsnd_hcic_exit_park_mode(BT_HDR *p, UINT16 handle);
extern BOOLEAN btsnd_hcic_switch_role(BD_ADDR bd_addr, UINT8 role);
extern BOOLEAN btsnd_hcic_write_policy_set(UINT16 handle, UINT16 settings);
extern BOOLEAN btsnd_hcic_reset(void);
extern void btsnd_hcic_set_event_filter(BT_HDR *p, UINT8 filt_type, UINT8 filt_cond_type,
                                        UINT8 *filt_cond, UINT8 filt_cond_len);
extern BOOLEAN btsnd_hcic_write_pin_type(UINT8 type);
extern void btsnd_hcic_read_stored_key(BT_HDR *p, BD_ADDR bd_addr, BOOLEAN read_all_flag);
extern void btsnd_hcic_write_stored_key(BT_HDR *p, UINT8 num_keys, BD_ADDR *bd_addr,
                                        LINK_KEY *link_key);
extern BOOLEAN btsnd_hcic_delete_stored_key(BD_ADDR bd_addr, BOOLEAN delete_all_flag);
extern void btsnd_hcic_change_name(void *buffer, BD_NAME name);
extern void btsnd_hcic_write_page_tout(BT_HDR *p, UINT16 timeout);
extern void btsnd_hcic_write_scan_enable(BT_HDR *p, UINT8 flag);
extern void btsnd_hcic_write_pagescan_cfg(BT_HDR *p, UINT16 interval, UINT16 window);
extern void btsnd_hcic_write_inqscan_cfg(BT_HDR *p, UINT16 interval, UINT16 window);
extern BOOLEAN btsnd_hcic_write_auth_enable(UINT8 flag);
extern BOOLEAN btsnd_hcic_write_encr_mode(UINT8 mode);
extern void btsnd_hcic_write_dev_class(BT_HDR *p, DEV_CLASS dev_class);
extern void btsnd_hcic_write_auto_flush_tout(BT_HDR *p, UINT16 handle, UINT16 timeout);
extern BOOLEAN btsnd_hcic_set_host_buf_size(UINT16 acl_len, UINT8 sco_len, UINT16 acl_num,
                                            UINT16 sco_num);
extern BOOLEAN btsnd_hcic_write_link_super_tout(UINT16 handle, UINT16 timeout);
extern void btsnd_hcic_write_cur_iac_lap(BT_HDR *p, UINT8 num_cur_iac, LAP * const iac_lap);
extern BOOLEAN btsnd_hcic_read_local_ver(void);
extern BOOLEAN btsnd_hcic_read_local_features(void);
extern void btsnd_hcic_read_buffer_size(BT_HDR *p);
extern BOOLEAN btsnd_hcic_read_bd_addr(void);
extern BOOLEAN btsnd_hcic_get_link_quality(UINT16 handle);
extern BOOLEAN btsnd_hcic_read_rssi(UINT16 handle);
extern BOOLEAN btsnd_hcic_set_afh_channels(UINT8 first, UINT8 last);
extern void btsnd_hcic_write_inqscan_type(BT_HDR *p, UINT8 type);
extern void btsnd_hcic_write_inquiry_mode(BT_HDR *p, UINT8 mode);
extern void btsnd_hcic_write_pagescan_type(BT_HDR *p, UINT8 type);
extern void btsnd_hcic_vendor_spec_cmd(void *buffer, UINT16 opcode, UINT8 len, UINT8 *p_data);

#ifdef __cplusplus
}
#endif

#endif /* HCIMSGS_H */

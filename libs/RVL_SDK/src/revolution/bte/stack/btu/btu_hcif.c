// Decompiled from RVL_SDK/src/revolution/bte/stack/btu/btu_hcif
// HCI event handlers that route connection-related events to BTM / L2CAP.

#include <harness_catalog.h>
#include <string.h>

#include "revolution/BTE/include/bt_target.h"
#include "revolution/BTE/gki/common/gki.h"
#include "revolution/BTE/stack/include/bt_types.h"
#include "revolution/BTE/stack/include/hcidefs.h"
#include "revolution/BTE/stack/include/btu.h"
#include "revolution/BTE/stack/btm/btm_int.h"
#include "revolution/BTE/stack/l2cap/l2c_int.h"
#include "revolution/BTE/include/bt_trace.h"
#include "revolution/BTE/main/bte_hcisu.h"

/* Connection handle mask (hcimsgs.h): keep only the 12-bit handle field. */
#define HCI_DATA_HANDLE_MASK 0x0FFF
#define HCID_GET_HANDLE(u16) ((UINT16)((u16) & HCI_DATA_HANDLE_MASK))

/* hidd_pm.c */
extern void hidd_pm_proc_mode_change(UINT8 hci_status, UINT8 mode,
                                     UINT16 interval);

/* Handlers defined below in this TU (retail passes the event length byte
   in the second argument). */
extern void btu_hcif_connection_comp_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_connection_request_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_qos_setup_comp_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_command_complete_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_command_status_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_link_key_notification_evt(UINT8 *p, UINT16 evt_len);
extern void btu_hcif_esco_connection_comp_evt(UINT8 *p, UINT16 evt_len);

void btu_hcif_process_event(BT_HDR *p_msg)
{
    UINT8 *p = (UINT8 *)(p_msg + 1) + p_msg->offset;
    UINT8 new_role;
    UINT8 event;
    UINT8 evt_len;
    UINT8 reason;
    UINT8 *p_name;
    UINT8 rmt_hci_status;
    UINT8 encr_enable;
    UINT16 enc_handle;
    UINT8 enc_hci_status;
    UINT8 role_hci_status;
    UINT16 interval;
    UINT8 mode;
    UINT16 hci_handle;
    UINT8 mode_hci_status;
    UINT16 handle;

    event = *p;
    evt_len = *(p + 1);

    /* While the controller is still coming up only command
       completion/status events are processed. */
    if (!btm_cb.devcb.state && event != HCI_COMMAND_COMPLETE_EVT &&
        event != HCI_COMMAND_STATUS_EVT)
        return;

    switch (event) {
    case HCI_INQUIRY_COMP_EVT:
        btm_process_inq_complete(*(p + 2));
        break;

    case HCI_INQUIRY_RESULT_EVT:
        btm_process_inq_results(p + 2, FALSE);
        break;

    case HCI_INQUIRY_RSSI_RESULT_EVT:
        btm_process_inq_results(p + 2, TRUE);
        break;

    case HCI_CONNECTION_COMP_EVT:
        btu_hcif_connection_comp_evt(p + 2, evt_len);
        break;

    case HCI_CONNECTION_REQUEST_EVT:
        btu_hcif_connection_request_evt(p + 2, evt_len);
        break;

    case HCI_DISCONNECTION_COMP_EVT:
        reason = p[5];
        handle = (UINT16)((p[3] + (p[4] << 8)) & 0x0FFF);

        if (!l2c_link_hci_disc_comp(handle, reason))
            btm_sco_removed(handle, reason);
        btm_sec_disconnected(handle, reason);
        break;

    case HCI_AUTHENTICATION_COMP_EVT:
        btm_sec_auth_complete((UINT16)(p[3] + (p[4] << 8)), p[2]);
        break;

    case HCI_RMT_NAME_REQUEST_COMP_EVT: {
        BD_ADDR bd_name;

        rmt_hci_status = p[2];
        p_name = p + 9;

        /* BD_ADDR arrives little-endian in the event; stored reversed. */
        bd_name[5] = p[3];
        bd_name[4] = p[4];
        bd_name[3] = p[5];
        bd_name[2] = p[6];
        bd_name[1] = p[7];
        bd_name[0] = p[8];
        btm_process_remote_name(bd_name, p_name, (UINT16)(evt_len - 7),
                                rmt_hci_status);
        btm_sec_rmt_name_request_complete(bd_name, p_name, rmt_hci_status);
        break;
    }

    case HCI_ENCRYPTION_CHANGE_EVT:
        enc_handle = (UINT16)(p[3] + (p[4] << 8));
        enc_hci_status = p[2];
        encr_enable = p[5];

        btm_acl_encrypt_change(enc_handle, enc_hci_status, encr_enable);
        btm_sec_encrypt_change(enc_handle, enc_hci_status, encr_enable);
        break;

    case HCI_MASTER_LINK_KEY_COMP_EVT:
        btm_sec_mkey_comp_event((UINT16)(p[3] + (p[4] << 8)), p[2], p[5]);
        break;

    case HCI_READ_RMT_FEATURES_COMP_EVT:
        btm_read_remote_features_complete(p + 2);
        break;

    case HCI_READ_RMT_VERSION_COMP_EVT:
        btm_read_remote_version_complete(p + 2);
        break;

    case HCI_QOS_SETUP_COMP_EVT:
        btu_hcif_qos_setup_comp_evt(p + 2, evt_len);
        break;

    case HCI_COMMAND_COMPLETE_EVT:
        btu_hcif_command_complete_evt(p + 2, evt_len);
        break;

    case HCI_COMMAND_STATUS_EVT:
        btu_hcif_command_status_evt(p + 2, evt_len);
        break;

    case HCI_HARDWARE_ERROR_EVT:
        BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_ERROR, "Ctlr H/w error event");
        if (BTM_IsDeviceUp())
            BTM_DeviceReset(0);
        break;

    case HCI_ROLE_CHANGE_EVT: {
        BD_ADDR bd_addr;

        role_hci_status = p[2];

        /* BD_ADDR arrives little-endian in the event; stored reversed. */
        bd_addr[5] = p[3];
        bd_addr[4] = p[4];
        bd_addr[3] = p[5];
        bd_addr[2] = p[6];
        bd_addr[1] = p[7];
        bd_addr[0] = p[8];
        new_role = p[9];
        if (role_hci_status == 0)
            l2c_link_role_changed(bd_addr, new_role);
        btm_acl_role_changed(role_hci_status, bd_addr, new_role);
        break;
    }

    case HCI_NUM_COMPL_DATA_PKTS_EVT:
        l2c_link_process_num_completed_pkts(p + 2);
        break;

    case HCI_MODE_CHANGE_EVT:
        mode_hci_status = p[2];
        hci_handle = (UINT16)(p[3] + (p[4] << 8));
        mode = p[5];
        interval = (UINT16)(p[6] + (p[7] << 8));

        btm_sco_chk_pend_unpark(mode_hci_status, hci_handle, mode);
        btm_pm_proc_mode_change(mode_hci_status, hci_handle, mode, interval);
        hidd_pm_proc_mode_change(mode_hci_status, mode, interval);
        break;

    case HCI_RETURN_LINK_KEYS_EVT:
        if (*(p + 2) != 0) {
            *(p + 1) = 1;
            btm_return_link_keys_evt((tBTM_RETURN_LINK_KEYS_EVT *)(p + 1));
        }
        break;

    case HCI_PIN_CODE_REQUEST_EVT: {
        BD_ADDR bd_addr;

        bd_addr[5] = p[2];
        bd_addr[4] = p[3];
        bd_addr[3] = p[4];
        bd_addr[2] = p[5];
        bd_addr[1] = p[6];
        bd_addr[0] = p[7];
        l2c_pin_code_request(bd_addr);
        btm_sec_pin_code_request(bd_addr);
        break;
    }

    case HCI_LINK_KEY_REQUEST_EVT: {
        BD_ADDR bd_addr;

        bd_addr[5] = p[2];
        bd_addr[4] = p[3];
        bd_addr[3] = p[4];
        bd_addr[2] = p[5];
        bd_addr[1] = p[6];
        bd_addr[0] = p[7];
        btm_sec_link_key_request(bd_addr);
        break;
    }

    case HCI_LINK_KEY_NOTIFICATION_EVT:
        btu_hcif_link_key_notification_evt(p + 2, evt_len);
        break;

    case HCI_READ_CLOCK_OFF_COMP_EVT:
        if (*(p + 2) == 0) {
            UINT16 ha;
            UINT16 hb;
            UINT16 clock_offset;
            UINT16 hci_handle;

            ha = p[3];
            hb = p[4];
            hci_handle = (ha + (hb << 8)) & 0x0FFF;
            clock_offset = (UINT16)(p[5] + (p[6] << 8));

            btm_process_clk_off_comp_evt(hci_handle, clock_offset);
            btm_sec_update_clock_offset(hci_handle, clock_offset);
        }
        break;

    case HCI_QOS_VIOLATION_EVT:
        l2c_link_hci_qos_violation((UINT16)((p[2] + (p[3] << 8)) & 0x0FFF));
        break;

    case HCI_ESCO_CONNECTION_COMP_EVT:
        btu_hcif_esco_connection_comp_evt(p + 2, evt_len);
        break;

    case HCI_ESCO_CONNECTION_CHANGED_EVT:
        btm_esco_proc_conn_chg(p[2], (UINT16)(p[3] + (p[4] << 8)), p[5], p[6],
                               (UINT16)(p[7] + (p[8] << 8)),
                               (UINT16)(p[9] + (p[10] << 8)));
        break;

    case HCI_FLOW_SPECIFICATION_COMP_EVT: /* no handler */
        break;

    case 0xEF:
    case HCI_VENDOR_SPECIFIC_EVT:
        btm_vendor_specific_evt(p + 2, evt_len);
        break;
    }
}

/*******************************************************************************
**
** Function         btu_hcif_send_cmd
**
** Description      This function is called to check if it can send commands
**                  to the Host Controller. It may be passed the address of
**                  a packet to send.
**
** Returns          void
**
*******************************************************************************/
void btu_hcif_send_cmd(BT_HDR *p_buf)
{
    UINT16  opcode;
    BT_HDR *p_buf2;
    UINT8  *pp;

    /* If there are already commands in the queue, then enqueue this command */
    if ((p_buf) && (btu_cb.cmd_xmit_q.count))
    {
        GKI_enqueue (&btu_cb.cmd_xmit_q, p_buf);
        p_buf = NULL;
    }

    /* Allow for startup case, where no acks may be received */
    if ((!btu_cb.controller_cmd_window) && (!btm_cb.devcb.state))
    {
        btu_cb.controller_cmd_window = btu_cb.cmd_xmit_q.count + 1;
    }

    /* See if we can send anything */
    while (btu_cb.controller_cmd_window != 0)
    {
        if (!p_buf)
            p_buf = (BT_HDR *)GKI_dequeue (&btu_cb.cmd_xmit_q);

        if (!p_buf)
            break;

        /* Check if the command does not get a response */
        pp = (UINT8 *)(p_buf + 1) + p_buf->offset;
        STREAM_TO_UINT16 (opcode, pp);

        if ((opcode != HCI_RESET) && (opcode != HCI_HOST_NUM_PACKETS_DONE))
        {
            /* Save the command so we can issue a command complete event */
            if ((p_buf2 = (BT_HDR *)GKI_getpoolbuf (2)) != NULL)
            {
                memcpy (p_buf2, p_buf, sizeof (BT_HDR));

                memcpy ((UINT8 *)(p_buf2 + 1) + p_buf2->offset,
                        (UINT8 *)(p_buf + 1) + p_buf->offset,
                        p_buf->len);

                GKI_enqueue (&btu_cb.cmd_cmpl_q, p_buf2);
                btu_start_timer (&btu_cb.cmd_cmpl_timer, BTU_TTYPE_BTU_CMD_CMPL, 8);
            }
        }

        btu_cb.controller_cmd_window--;
        bte_hcisu_send ((HC_BT_HDR *)p_buf, BT_EVT_TO_LM_HCI_CMD);
        p_buf = NULL;
    }

    if (p_buf)
        GKI_enqueue (&btu_cb.cmd_xmit_q, p_buf);
}
/*******************************************************************************
**
** Function         btu_hcif_connection_comp_evt
**
** Description      Process HCI_CONNECTION_COMP_EVT. A connection has been
**                  established (or failed); notify BTM and L2CAP (ACL) or the
**                  SCO manager.
**
** Returns          void
**
*******************************************************************************/
void btu_hcif_connection_comp_evt(UINT8 *p, UINT16 evt_len)
{
    UINT8           status;
    UINT16          handle;
    BD_ADDR         bda;
    UINT8           link_type;
    UINT8           enc_mode;
    tBTM_ESCO_DATA  esco_data;

    STREAM_TO_UINT8  (status, p);
    STREAM_TO_UINT16 (handle, p);
    STREAM_TO_BDADDR (bda, p);
    STREAM_TO_UINT8  (link_type, p);
    STREAM_TO_UINT8  (enc_mode, p);

    handle = HCID_GET_HANDLE (handle);

    if (link_type == HCI_LINK_TYPE_ACL)
    {
        btm_sec_connected (bda, handle, status, enc_mode);

        l2c_link_hci_conn_comp (status, handle, bda);
    }
    else
    {
        /* For SCO/ESCO the link type member is already 0 (SCO) after the
           zero-init; only the BD_ADDR needs copying in. */
        memset (&esco_data, 0, sizeof(tBTM_ESCO_DATA));
        memcpy (esco_data.bd_addr, bda, BD_ADDR_LEN);
        btm_sco_connected (status, bda, handle, &esco_data);
    }
}
/*******************************************************************************
**
** Function         btu_hcif_connection_request_evt
**
** Description      Process HCI_CONNECTION_REQUEST_EVT. The remote device is
**                  asking to connect; route the request through the security
**                  manager (ACL) or SCO manager depending on the link type.
**
** Returns          void
**
*******************************************************************************/
void btu_hcif_connection_request_evt(UINT8 *p, UINT16 evt_len)
{
    BD_ADDR   bda;
    DEV_CLASS dc;
    UINT8     link_type;

    STREAM_TO_BDADDR (bda, p);
    STREAM_TO_DEVCLASS (dc, p);
    STREAM_TO_UINT8  (link_type, p);

    /* Pass the request to the security manager to check connect filters
       before forwarding to L2CAP. */
    if (link_type == HCI_LINK_TYPE_ACL)
    {
        btm_sec_conn_req (bda, dc);
    }
    else
    {
        btm_sco_conn_req (bda, dc, link_type);
    }
}

void btu_hcif_qos_setup_comp_evt(UINT8 *p, UINT16 evt_len)
{
    UINT8     status;
    UINT16    handle;
    FLOW_SPEC flow;

    /* status (p[0]), the connection handle (p[1..2], little-endian) and the
       five 32-bit flow-spec fields follow the two 8-bit qualifiers. The
       FLOW_SPEC struct carries 2 bytes of padding after service_type, so the
       32-bit fields line up with the event layout. */
    STREAM_TO_UINT8  (status, p);
    STREAM_TO_UINT16 (handle, p);
    STREAM_TO_UINT8  (flow.qos_flags, p);
    STREAM_TO_UINT8  (flow.service_type, p);
    STREAM_TO_UINT32 (flow.token_rate, p);
    STREAM_TO_UINT32 (flow.peak_bandwidth, p);
    STREAM_TO_UINT32 (flow.latency, p);
    STREAM_TO_UINT32 (flow.delay_variation, p);

    btm_qos_setup_complete (status, handle, &flow);
}

/*******************************************************************************
**
** Function         btu_hcif_esco_connection_comp_evt
**
** Description      Process HCI_ESCO_CONNECTION_COMP_EVT. An eSCO/SCO connection
**                  has completed; route the result (including the eSCO
**                  parameters) to the SCO manager.
**
** Returns          void
**
*******************************************************************************/
void btu_hcif_esco_connection_comp_evt(UINT8 *p, UINT16 evt_len)
{
    tBTM_ESCO_DATA  esco_data;
    UINT16          handle;
    BD_ADDR         bda;
    UINT8           status;

    /* status (p[0]), connection handle (p[1..2], little-endian) and the
       device address (p[3..8]) are extracted straight from the event. The
       bd_addr is stored with its byte order reversed (big-endian) to match
       the internal BD_ADDR representation. */
    STREAM_TO_UINT8  (status, p);
    STREAM_TO_UINT16 (handle, p);
    STREAM_TO_BDADDR (bda, p);

    /* Remaining eSCO parameters follow the link key in the event layout. */
    STREAM_TO_UINT8  (esco_data.link_type, p);
    STREAM_TO_UINT8  (esco_data.tx_interval, p);
    STREAM_TO_UINT8  (esco_data.retrans_window, p);
    STREAM_TO_UINT16 (esco_data.rx_pkt_len, p);
    STREAM_TO_UINT16 (esco_data.tx_pkt_len, p);
    STREAM_TO_UINT8  (esco_data.air_mode, p);

    /* Copy the reversed BD_ADDR into the eSCO data block before notifying. */
    memcpy (esco_data.bd_addr, bda, BD_ADDR_LEN);

    btm_sco_connected (status, bda, handle, &esco_data);
}

void btu_hcif_hdl_command_complete(UINT16 opcode, UINT8 *p, UINT16 evt_len)
{
    switch (opcode)
    {
    case HCI_RESET:
        btm_reset_complete();
        break;

    case HCI_INQUIRY_CANCEL:
        btm_process_inq_complete(0);
        break;

    case HCI_SET_EVENT_FILTER:
        btm_event_filter_complete(p);
        break;

    case HCI_READ_STORED_LINK_KEY:
        btm_read_stored_link_key_complete(p);
        break;

    case HCI_WRITE_STORED_LINK_KEY:
        btm_write_stored_link_key_complete(p);
        break;

    case HCI_DELETE_STORED_LINK_KEY:
        btm_delete_stored_link_key_complete(p);
        break;

    case HCI_READ_LOCAL_VERSION_INFO:
        btm_read_local_version_complete(p, evt_len);
        break;

    case HCI_READ_POLICY_SETTINGS:
        btm_read_link_policy_complete(p);
        break;

    case HCI_READ_BUFFER_SIZE:
        btm_read_hci_buf_size_complete(p, evt_len);
        break;

    case HCI_READ_LOCAL_FEATURES:
        btm_read_local_features_complete(p, evt_len);
        break;

    case HCI_READ_LOCAL_NAME:
        btm_read_local_name_complete(p, evt_len);
        break;

    case HCI_READ_BD_ADDR:
        btm_read_local_addr_complete(p, evt_len);
        break;

    case HCI_GET_LINK_QUALITY:
        btm_read_link_quality_complete(p);
        break;

    case HCI_READ_RSSI:
        btm_read_rssi_complete(p);
        break;

    default:
        if ((opcode & HCI_GRP_VENDOR_SPECIFIC) == HCI_GRP_VENDOR_SPECIFIC)
            btm_vsc_complete(p, opcode, evt_len);
        break;
    }
}
void btu_hcif_command_complete_evt(UINT8 *p, UINT16 evt_len)
{
    UINT16  cc_opcode;
    BT_HDR *p_cmd;
    UINT8  *p_dequeued;
    UINT16  queued_opcode;

    /* The first event byte reports how many commands the controller can
       still accept; the next two bytes are the completed command opcode. */
    btu_cb.controller_cmd_window = p[0];
    cc_opcode = (UINT16)(p[1] + (p[2] << 8));

    /* Only a handful of commands leave a pending command queued that must be
       dequeued and freed when its completion arrives. */
    if ((cc_opcode != HCI_RESET) &&
        (cc_opcode != HCI_HOST_NUM_PACKETS_DONE) &&
        (cc_opcode != HCI_COMMAND_NONE))
    {
        p_cmd = (BT_HDR *)GKI_dequeue (&btu_cb.cmd_cmpl_q);
        if (p_cmd)
        {
            p_dequeued = (UINT8 *)(p_cmd + 1);
            queued_opcode = (UINT16)(p_dequeued[0] + (p_dequeued[1] << 8));

            /* A vendor-specific command whose opcode does not match the one
               just completed is re-queued rather than freed. */
            if ((cc_opcode == 0xFC4C) && (queued_opcode != cc_opcode))
            {
                GKI_enqueue_head (&btu_cb.cmd_cmpl_q, p_cmd);
                return;
            }

            GKI_freebuf (p_cmd);
        }

        /* Restart or stop the command-complete timeout timer depending on
           whether queued commands remain. */
        if (!GKI_queue_is_empty (&btu_cb.cmd_cmpl_q))
            btu_start_timer (&btu_cb.cmd_cmpl_timer, BTU_TTYPE_BTU_CMD_CMPL, 8);
        else
            btu_stop_timer (&btu_cb.cmd_cmpl_timer);
    }

    /* Dispatch the completion and try to send the next queued command. */
    btu_hcif_hdl_command_complete (cc_opcode, p + 3, evt_len - 3);
    btu_hcif_send_cmd (0);
}

void btu_hcif_hdl_command_status(UINT16 opcode, UINT8 num_hci_cmds, UINT8 *p_data)
{
    switch (opcode)
    {
    case 0x0801:   /* HCI_READ_LOCAL_VERSION_INFO_INFORMATION */
    case 0x0803:   /* HCI_READ_LOCAL_SUPPORTED_FEATURES */
    case 0x0804:   /* HCI_READ_LOCAL_EXTENDED_FEATURES */
    case 0x0805:   /* HCI_READ_BUFFER_SIZE */
    case 0x0806:   /* HCI_READ_BD_ADDR */
        btm_pm_proc_cmd_status(num_hci_cmds);
        return;
    default:
        break;
    }

    if (num_hci_cmds == 0)
        return;

    switch (opcode)
    {
    case 0x0401:   /* HCI_INQUIRY */
        btm_process_inq_complete(num_hci_cmds);
        break;

    case 0x0419:   /* HCI_REMOTE_NAME_REQUEST */
        btm_process_remote_name(0, 0, 0, num_hci_cmds);
        btm_sec_rmt_name_request_complete(0, 0, num_hci_cmds);
        break;

    case 0x000D:   /* HCI_QOS_SETUP */
        btm_qos_setup_complete(num_hci_cmds, 0, 0);
        break;

    case 0x080B:   /* HCI_READ_LINK_POLICY_SETTINGS */
        btm_acl_role_changed(num_hci_cmds, 0, 0xFF);
        l2c_link_role_change_failed();
        break;

    case 0x0405:   /* HCI_CREATE_CONNECTION */
        if (p_data != NULL)
        {
            BD_ADDR bd_addr;

            bd_addr[5] = p_data[1];
            bd_addr[4] = p_data[2];
            bd_addr[3] = p_data[3];
            bd_addr[2] = p_data[4];
            bd_addr[1] = p_data[5];
            bd_addr[0] = p_data[6];

            btm_sec_connected(bd_addr, 0xFFFF, num_hci_cmds, 0);
            l2c_link_hci_conn_comp(num_hci_cmds, 0xFFFF, bd_addr);
        }
        break;

    case 0x0428:   /* HCI_ADD_SCO_CONNECTION */
        if (p_data != NULL)
        {
            UINT16 handle = (UINT16)(p_data[1] + (p_data[2] << 8));

            if (btm_is_sco_active(handle))
                btm_esco_proc_conn_chg(num_hci_cmds, handle, 0, 0, 0, 0);
            else
            {
                tBTM_ESCO_DATA esco_data;
                btm_sco_connected(num_hci_cmds, 0, handle, &esco_data);
            }
        }
        break;

    default:
        if ((opcode & 0xFC00) == 0xFC00)
            btm_vsc_complete(p_data, opcode, 1);
        break;
    }
}

void btu_hcif_command_status_evt(UINT8 *p, UINT16 evt_len)
{
    UINT8   num_hci_cmds;
    UINT8   status;
    UINT16  opcode;
    UINT8  *p_data;
    BT_HDR *p_cmd;
    UINT16  queued_opcode;

    /* HCI Command Status: [0] = commands still allowed, [1] = status,
       [2..3] = opcode of the command the controller just accepted. */
    num_hci_cmds = p[0];
    status = p[1];

    p_cmd = NULL;
    p_data = NULL;

    btu_cb.controller_cmd_window = status;
    opcode = (UINT16)((UINT16)p[2] + ((UINT16)p[3] << 8));

    /* Commands that never produce a completion do not leave a queued copy. */
    if ((opcode != HCI_RESET) &&
        (opcode != HCI_HOST_NUM_PACKETS_DONE) &&
        (opcode != HCI_COMMAND_NONE))
    {
        p_cmd = (BT_HDR *)GKI_dequeue (&btu_cb.cmd_cmpl_q);
        if (p_cmd)
        {
            UINT8 *p_dequeued = (UINT8 *)(p_cmd + 1) + p_cmd->offset;
            queued_opcode = (UINT16)((UINT16)p_dequeued[0] + ((UINT16)p_dequeued[1] << 8));
            p_data = p_dequeued + 2;

            if (queued_opcode != opcode)
            {
                p_data = NULL;
                BT_TRACE_2(TRACE_LAYER_HCI, TRACE_TYPE_WARNING, "Event mismatch opcode=%X cmd opcode=%X",
                         opcode, queued_opcode);
            }
        }

        /* Restart or stop the command timeout timer depending on whether
           commands remain queued for completion. */
        if (!GKI_queue_is_empty (&btu_cb.cmd_cmpl_q))
            btu_start_timer (&btu_cb.cmd_cmpl_timer, BTU_TTYPE_BTU_CMD_CMPL, 8);
        else
            btu_stop_timer (&btu_cb.cmd_cmpl_timer);
    }

    /* Dispatch the status; the queued copy (if any) carried the command
       parameters that accompany the status payload. */
    btu_hcif_hdl_command_status (opcode, num_hci_cmds, p_data);
    if (p_cmd)
        GKI_freebuf (p_cmd);

    btu_hcif_send_cmd (0);
}

void btu_hcif_cmd_timeout(void)
{
    BT_HDR  *p_cmd;
    UINT8   *p;
    UINT16   opcode;

    btu_cb.controller_cmd_window = 1;

    p_cmd = (BT_HDR *)GKI_dequeue(&btu_cb.cmd_cmpl_q);
    if (p_cmd == NULL)
    {
        BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_WARNING, "Cmd timeout; no cmd in queue");
        return;
    }

    if (!GKI_queue_is_empty(&btu_cb.cmd_cmpl_q))
        btu_start_timer(&btu_cb.cmd_cmpl_timer, BTU_TTYPE_BTU_CMD_CMPL, 8);

    p = (UINT8 *)(p_cmd + 1) + p_cmd->offset;

    opcode = (UINT16)(p[0] + (p[1] << 8));
    BT_TRACE_1(TRACE_LAYER_HCI, TRACE_TYPE_WARNING, "BTU HCI command timeout - cmd opcode = 0x%02x", opcode);

    switch (opcode)
    {
    case 0x000D:
    case 0x0401:
    case 0x0405:
    case 0x0419:
    case 0x0801:
    case 0x0803:
    case 0x0804:
    case 0x0805:
    case 0x0806:
        btu_hcif_hdl_command_status(opcode, 0x1F, p + 2);
        break;

    default:
        {
            UINT8 status = 0x1F;
            btu_hcif_hdl_command_complete(opcode, &status, 1);
        }
        break;
    }

    GKI_freebuf(p_cmd);
    btm_report_device_status(2);
    btu_hcif_send_cmd(0);
}

/*******************************************************************************
**
** Function         btu_hcif_link_key_notification_evt
**
** Description      Process HCI_LINK_KEY_NOTIFICATION_EVT. A link key has been
**                  generated/updated for a device; forward it to the security
**                  manager along with the key type.
**
** Returns          void
**
*******************************************************************************/
void btu_hcif_link_key_notification_evt(UINT8 *p, UINT16 evt_len)
{
    BD_ADDR   bda;
    LINK_KEY  key;
    UINT8     key_type;

    STREAM_TO_BDADDR (bda, p);            /* p[0..5]  */
    STREAM_TO_ARRAY16 (key, p);           /* p[6..21] (byte order reversed) */
    STREAM_TO_UINT8  (key_type, p);       /* p[22]    */

    btm_sec_link_key_notification (bda, key, key_type);
}

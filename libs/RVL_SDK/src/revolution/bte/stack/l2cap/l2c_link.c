// L2CAP link management - RVL retail slice.
// High-level C reconstruction of the Broadcom BTE l2c_link module.


#include <string.h>

#include <revolution/BTE/include/bt_target.h>
#include <revolution/BTE/stack/include/bt_types.h>
#include <revolution/BTE/gki/common/gki.h>
#include <revolution/BTE/stack/include/btu.h>
#include <revolution/BTE/stack/btm/btm_int.h>
#include <revolution/BTE/stack/l2cap/l2c_int.h>
#include <revolution/BTE/include/bt_trace.h>
#include <revolution/BTE/main/bte_hcisu.h>

#define L2CAP_HIGH_PRIORITY_MIN_XMIT_QUOTA 3

/* HCI command senders (hcicmds.c) */
extern void btsnd_hcic_accept_conn(BT_HDR *p_buf, BD_ADDR p_bd_addr,
                                   UINT8 role);
extern void btsnd_hcic_reject_conn(BT_HDR *p_buf, BD_ADDR p_bd_addr,
                                   UINT8 reason);

/*******************************************************************************
 * Link event handlers
 *******************************************************************************/

void l2c_link_hci_conn_req(BD_ADDR p_bd_addr)
{
    BT_HDR *p_buf;
    tL2C_LCB *p_lcb;
    UINT8 role;

    p_buf = (BT_HDR *)GKI_getpoolbuf(GKI_POOL_ID_2);
    if (p_buf == NULL)
        return;

    p_lcb = l2cu_find_lcb_by_bd_addr(p_bd_addr);
    if (p_lcb == NULL)
    {
        p_lcb = l2cu_allocate_lcb(p_bd_addr);
        if (p_lcb == NULL)
        {
            btsnd_hcic_reject_conn(p_buf, p_bd_addr, HCI_ERR_PEER_LOW_RESOURCES);
            L2CAP_TRACE_ERROR0("L2CAP failed to allocate LCB");
            return;
        }

        role = l2cu_get_conn_role();
        p_lcb->link_role = role;
        btsnd_hcic_accept_conn(p_buf, p_bd_addr, role);
        p_lcb->link_state = LST_CONNECTING;
        btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 60);
        return;
    }

    if ((p_lcb->link_state == LST_CONNECTING) ||
        (p_lcb->link_state == LST_CONNECT_HOLDING))
    {
        btsnd_hcic_accept_conn(p_buf, p_bd_addr, p_lcb->link_role);
        p_lcb->link_state = LST_CONNECTING;
        return;
    }

    if (p_lcb->link_state == LST_DISCONNECTING)
    {
        btsnd_hcic_reject_conn(p_buf, p_bd_addr, HCI_ERR_PEER_POWER_OFF);
        return;
    }

    L2CAP_TRACE_ERROR0("L2CAP got conn_req while connected");
    GKI_freebuf(p_buf);
}

BOOLEAN l2c_link_hci_conn_comp(UINT8 status, UINT16 handle, BD_ADDR p_bd_addr)
{
    tL2C_CONN_INFO ci;
    tL2C_LCB *p_lcb;
    tL2C_CCB *p_ccb;
    tL2C_CCB *p_next_ccb;
    tBTM_SEC_DEV_REC *p_dev_rec;

    ci.status = status;
    memcpy(ci.bd_addr, p_bd_addr, BD_ADDR_LEN);

    p_lcb = l2cu_find_lcb_by_bd_addr(ci.bd_addr);
    if (p_lcb == NULL)
    {
        if (!btm_sec_is_bonding(handle))
            L2CAP_TRACE_WARNING0("L2CAP got conn_comp for unknown BD_ADDR");
        return FALSE;
    }

    if (p_lcb->link_state != LST_CONNECTING)
    {
        L2CAP_TRACE_ERROR2(
            "L2CAP got conn_comp in bad state: %d  status: 0x%d",
            p_lcb->link_state, status);
        if (status != HCI_SUCCESS)
            l2c_link_hci_disc_comp(p_lcb->handle, status);
        return FALSE;
    }

    p_lcb->handle = handle;

    if (ci.status == HCI_SUCCESS)
    {
        p_lcb->link_state = LST_CONNECTED;

        p_dev_rec = btm_find_dev(p_bd_addr);
        if (p_dev_rec != NULL)
        {
            btm_acl_created(ci.bd_addr, p_dev_rec->dev_class,
                            p_dev_rec->sec_bd_name, handle,
                            p_lcb->link_role);
        }
        else
        {
            btm_acl_created(ci.bd_addr, NULL, NULL, handle,
                            p_lcb->link_role);
        }

        l2c_process_held_packets(FALSE);
        btu_stop_timer(&p_lcb->timer_entry);

        for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL;
             p_ccb = p_ccb->p_next_ccb)
        {
            l2c_csm_execute(p_ccb, L2CEVT_LP_CONNECT_CFM, ci.bd_addr);
        }

        if (p_lcb->p_echo_rsp_cb != NULL)
        {
            l2cu_send_peer_echo_req(p_lcb, NULL, 0);
            btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 30);
        }
        else if (p_lcb->p_first_ccb == NULL)
        {
            btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 60);
        }
    }
    else
    {
        if ((ci.status == HCI_ERR_MAX_NUM_OF_CONNECTIONS) &&
            l2cu_lcb_disconnecting())
        {
            p_lcb->link_state = LST_CONNECT_HOLDING;
            p_lcb->handle = HCI_INVALID_HANDLE;
        }
        else
        {
            for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL;
                 p_ccb = p_next_ccb)
            {
                p_next_ccb = p_ccb->p_next_ccb;
                l2c_csm_execute(p_ccb, L2CEVT_LP_CONNECT_CFM_NEG,
                                ci.bd_addr);
            }
            l2cu_release_lcb(p_lcb);
        }
    }

    return TRUE;
}

void l2c_link_sec_comp(BD_ADDR p_bd_addr, void *p_ref_data, UINT8 status)
{
    tL2C_CONN_INFO ci;
    tL2C_LCB *p_lcb;
    tL2C_CCB *p_ccb;
    tL2C_CCB *p_next_ccb;
    UINT8 event;

    ci.status = status;
    memcpy(ci.bd_addr, p_bd_addr, BD_ADDR_LEN);

    if ((p_lcb = l2cu_find_lcb_by_bd_addr(p_bd_addr)) == NULL)
    {
        L2CAP_TRACE_WARNING0("L2CAP got sec_comp for unknown BD_ADDR");
        return;
    }

    for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL; p_ccb = p_next_ccb)
    {
        p_next_ccb = p_ccb->p_next_ccb;

        if (status == 0)
            event = L2CEVT_SEC_COMP;
        else
            event = L2CEVT_SEC_COMP_NEG;

        l2c_csm_execute(p_ccb, event, &ci);
    }
}

BOOLEAN l2c_link_hci_disc_comp(UINT16 handle, UINT8 reason)
{
    tL2C_LCB *p_lcb;
    BOOLEAN found = TRUE;
    UINT8 disconnect_reason = reason;
    tL2C_CCB *p_ccb;
    tL2C_CCB *p_next_ccb;

    p_lcb = l2cu_find_lcb_by_handle(handle);
    if (p_lcb == NULL)
    {
        found = FALSE;
    }
    else
    {
        if (btm_cb.acl_disc_reason != HCI_ERR_HOST_REJECT_SECURITY)
            btm_cb.acl_disc_reason = disconnect_reason;

        for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL; p_ccb = p_next_ccb)
        {
            p_next_ccb = p_ccb->p_next_ccb;
            l2c_csm_execute(p_ccb, L2CEVT_LP_DISCONNECT_IND,
                            &disconnect_reason);
        }

        btm_sco_acl_removed(p_lcb->remote_bd_addr);
        l2cu_release_lcb(p_lcb);
    }

    p_lcb = l2cu_find_lcb_by_state(LST_CONNECT_HOLDING);
    if (p_lcb != NULL)
        l2cu_create_conn(p_lcb);

    return found;
}

BOOLEAN l2c_link_hci_qos_violation(UINT16 handle)
{
    tL2C_LCB *p_lcb;
    tL2C_CCB *p_ccb;

    p_lcb = l2cu_find_lcb_by_handle(handle);
    if (p_lcb == NULL)
        return FALSE;

    for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL;
         p_ccb = p_ccb->p_next_ccb)
    {
        if (p_ccb->p_rcb->api.pL2CA_QoSViolationInd_Cb != NULL)
            l2c_csm_execute(p_ccb, L2CEVT_LP_QOS_VIOLATION_IND, NULL);
    }

    return TRUE;
}

void l2c_link_timeout(tL2C_LCB *p_lcb)
{
    tL2C_CCB *p_ccb;
    tL2C_CCB *p_next_ccb;
    tL2CA_ECHO_RSP_CB *p_echo_cb;
    tBTM_STATUS status;
    UINT16 timeout;

    if ((p_lcb->link_state == LST_CONNECTING_WAIT_SWITCH) ||
        (p_lcb->link_state == LST_CONNECTING) ||
        (p_lcb->link_state == LST_CONNECT_HOLDING) ||
        (p_lcb->link_state == LST_DISCONNECTING))
    {
        for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL;
             p_ccb = p_next_ccb)
        {
            p_next_ccb = p_ccb->p_next_ccb;
            l2c_csm_execute(p_ccb, L2CEVT_LP_DISCONNECT_IND, NULL);
        }
        l2cu_release_lcb(p_lcb);
    }

    if (p_lcb->link_state != LST_CONNECTED)
        return;

    p_echo_cb = p_lcb->p_echo_rsp_cb;
    if (p_echo_cb != NULL)
    {
        p_lcb->p_echo_rsp_cb = NULL;
        (*p_echo_cb)(L2CAP_PING_RESULT_NO_RESP);
        L2CAP_TRACE_WARNING0("L2CAP - ping timeout");

        for (p_ccb = p_lcb->p_first_ccb; p_ccb != NULL;
             p_ccb = p_next_ccb)
        {
            p_next_ccb = p_ccb->p_next_ccb;
            l2c_csm_execute(p_ccb, L2CEVT_LP_DISCONNECT_IND, NULL);
        }
    }

    if (p_lcb->p_first_ccb == NULL)
    {
        status = btm_sec_disconnect(p_lcb->handle, HCI_ERR_PEER_USER);
        if (status == BTM_CMD_STARTED)
        {
            p_lcb->link_state = LST_DISCONNECTING;
            timeout = 30;
        }
        else if (status == BTM_SUCCESS)
        {
            p_lcb->link_state = LST_DISCONNECTING;
            timeout = 0xFFFF;
        }
        else
        {
            timeout = 1;
        }

        if (timeout != 0xFFFF)
            btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK,
                            timeout);
    }
    else
    {
        l2c_link_check_send_pkts(p_lcb, NULL, NULL);
    }
}

BOOLEAN l2c_link_send_to_lower(tL2C_LCB *p_lcb, BT_HDR *p_buf)
{
    UINT16 num_segments;

    if (p_buf->len <= btu_cb.hcit_acl_pkt_size)
    {
        p_lcb->link_xmit_window--;
        p_lcb->sent_not_acked++;
        l2cb.controller_xmit_window--;
        bte_hcisu_send((HC_BT_HDR *)p_buf, BT_EVT_TO_LM_HCI_ACL);
    }
    else
    {
        num_segments = (p_buf->len + btu_cb.hcit_acl_data_size - 5) /
                       btu_cb.hcit_acl_data_size;

        if (num_segments > l2cb.controller_xmit_window)
        {
            num_segments = l2cb.controller_xmit_window;
            p_buf->layer_specific = num_segments;
            p_lcb->partial_segment_being_sent = TRUE;
        }

        if (num_segments > p_lcb->link_xmit_window)
        {
            num_segments = p_lcb->link_xmit_window;
            p_buf->layer_specific = num_segments;
            p_lcb->partial_segment_being_sent = TRUE;
        }

        l2cb.controller_xmit_window -= num_segments;
        p_lcb->link_xmit_window -= num_segments;
        p_lcb->sent_not_acked += num_segments;
        bte_hcisu_send((HC_BT_HDR *)p_buf, BT_EVT_TO_LM_HCI_ACL);
    }

    return TRUE;
}

void l2c_link_check_send_pkts(tL2C_LCB *p_lcb, tL2C_CCB *p_ccb,
                              BT_HDR *p_buf)
{
    tL2C_CCB *p_iter;

    (void)p_ccb;

    if (p_buf != NULL)
    {
        if ((p_lcb->link_xmit_data_q.count >= p_lcb->congestion_start) &&
            (p_lcb->is_congested == FALSE))
        {
            for (p_iter = p_lcb->p_first_ccb; p_iter != NULL;
                 p_iter = p_iter->p_next_ccb)
            {
                L2CAP_TRACE_WARNING1(
                    "L2CAP - Congested(), CID: 0x%04x, Congested",
                    p_iter->local_cid);

                if (p_iter->p_rcb->api.pL2CA_CongestionStatus_Cb != NULL)
                {
                    L2CAP_TRACE_API1(
                        "L2CAP - Calling CongestionStatus_Cb(), CID: 0x%04x, Congested",
                        p_iter->local_cid);
                    (*p_iter->p_rcb->api.pL2CA_CongestionStatus_Cb)(
                        p_iter->local_cid, TRUE);
                }
            }
            p_lcb->is_congested = TRUE;
        }

        if (p_lcb->link_xmit_data_q.count <= p_lcb->congestion_discard)
        {
            p_buf->layer_specific = 0;
            GKI_enqueue(&p_lcb->link_xmit_data_q, p_buf);
        }
        else
        {
            GKI_freebuf(p_buf);
            L2CAP_TRACE_WARNING0("!!! L2CAP - buffer dropped");
        }
    }

    if (p_lcb->partial_segment_being_sent != FALSE)
        return;

    {
        tBTM_PM_MODE power_mode;

        if ((BTM_ReadPowerMode(p_lcb->remote_bd_addr, &power_mode) ==
             BTM_SUCCESS) &&
            (power_mode == BTM_PM_STS_PARK) &&
            (p_lcb->link_xmit_data_q.count != 0))
        {
            tBTM_PM_PWR_MD power_md;

            power_md.mode = BTM_PM_MD_ACTIVE;
            BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, p_lcb->remote_bd_addr,
                             &power_md);
            btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 1);
            return;
        }
    }

    while ((l2cb.controller_xmit_window != 0) &&
           (p_lcb->link_xmit_window != 0))
    {
        BT_HDR *p_head = (BT_HDR *)p_lcb->link_xmit_data_q.p_first;

        if ((p_head == NULL) || (p_head->layer_specific != 0))
            break;

        if (p_lcb->partial_segment_being_sent != FALSE)
            return;

        p_buf = (BT_HDR *)GKI_dequeue(&p_lcb->link_xmit_data_q);
        if (p_buf == NULL)
            break;

        if (l2c_link_send_to_lower(p_lcb, p_buf) == FALSE)
            break;
    }

    if (p_lcb->partial_segment_being_sent != FALSE)
        return;

    if ((p_lcb->link_xmit_data_q.count != 0) &&
        (p_lcb->link_xmit_window != 0))
    {
        btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 2);
    }

    if (p_lcb->is_congested == FALSE)
        return;

    if (p_lcb->link_xmit_data_q.count > p_lcb->congestion_end)
        return;

    p_lcb->is_congested = FALSE;
    for (p_iter = p_lcb->p_first_ccb; p_iter != NULL;
         p_iter = p_iter->p_next_ccb)
    {
        if (p_iter->p_rcb->api.pL2CA_CongestionStatus_Cb != NULL)
        {
            L2CAP_TRACE_API1(
                "L2CAP - Calling CongestionStatus_Cb(), CID: 0x%04x, Uncongested",
                p_iter->local_cid);
            (*p_iter->p_rcb->api.pL2CA_CongestionStatus_Cb)(
                p_iter->local_cid, FALSE);

            if (p_lcb->is_congested != FALSE)
                return;
        }
    }
}

void l2c_link_adjust_allocation(void)
{
    UINT16 xx;
    tL2C_LCB *p_lcb;
    UINT16 quota;
    int num_links_active = 0;
    tL2C_CB *p_cb = &l2cb;

    if (p_cb->num_links_active == 0)
        return;

    if (p_cb->lcb_pool[0].in_use && (p_cb->lcb_pool[0].acl_priority == TRUE))
        num_links_active = 1;
    if (p_cb->lcb_pool[1].in_use && (p_cb->lcb_pool[1].acl_priority == TRUE))
        num_links_active++;
    if (p_cb->lcb_pool[2].in_use && (p_cb->lcb_pool[2].acl_priority == TRUE))
        num_links_active++;
    if (p_cb->lcb_pool[3].in_use && (p_cb->lcb_pool[3].acl_priority == TRUE))
        num_links_active++;

    quota = l2cb.num_lm_acl_bufs / l2cb.num_links_active + 1;

    for (xx = 0, p_lcb = l2cb.lcb_pool; xx < MAX_L2CAP_LINKS;
         xx++, p_lcb++)
    {
        if (p_lcb->in_use)
        {
            if ((num_links_active == 0) || (p_lcb->acl_priority == TRUE))
            {
                p_lcb->link_xmit_quota = quota;
                p_lcb->link_xmit_window = quota;
            }
            else
            {
                p_lcb->link_xmit_quota = L2CAP_HIGH_PRIORITY_MIN_XMIT_QUOTA;
                p_lcb->link_xmit_window = L2CAP_HIGH_PRIORITY_MIN_XMIT_QUOTA;
            }

            p_lcb->congestion_start =
                (UINT16)(p_lcb->link_xmit_quota * 0x78 / 100);
            p_lcb->congestion_end =
                (p_lcb->congestion_start > 3) ?
                    (p_lcb->congestion_start - 3) : 0;
            p_lcb->congestion_discard = p_lcb->congestion_start + 2;

            L2CAP_TRACE_DEBUG6(
                "LCB %d Priority:%d XmitWindow:%d Congestion Start:%d End:%d Discard:%d",
                xx, p_lcb->acl_priority, p_lcb->link_xmit_window,
                p_lcb->congestion_start, p_lcb->congestion_end,
                p_lcb->congestion_discard);
        }
    }
}

void l2c_link_process_num_completed_pkts(UINT8 *p_data)
{
    UINT8 num_handles = p_data[0];
    UINT8 xx;
    UINT8 *p = p_data + 1;

    for (xx = 0; xx < num_handles; xx++)
    {
        UINT16 handle = (UINT16)(p[0] + (p[1] << 8));
        UINT16 num_completed = (UINT16)(p[2] + (p[3] << 8));
        tL2C_LCB *p_lcb;

        p += 4;
        p_lcb = l2cu_find_lcb_by_handle(handle);
        if (p_lcb != NULL)
        {
            p_lcb->link_xmit_window += num_completed;
            if (p_lcb->link_xmit_window > p_lcb->link_xmit_quota)
                p_lcb->link_xmit_window = p_lcb->link_xmit_quota;

            if (p_lcb->sent_not_acked > num_completed)
                p_lcb->sent_not_acked -= num_completed;
            else
                p_lcb->sent_not_acked = 0;

            l2cb.controller_xmit_window += num_completed;
            l2c_link_check_send_pkts(p_lcb, NULL, NULL);
        }
    }
}

void l2c_link_processs_num_bufs(UINT16 num_lm_acl_bufs)
{
    l2cb.num_lm_acl_bufs = num_lm_acl_bufs;
    l2cb.controller_xmit_window = num_lm_acl_bufs;
}

BT_HDR *l2cap_link_chk_pkt_start(BT_HDR *p_buf)
{
    UINT8 *p_data;
    UINT16 handle_info;
    UINT16 acl_len;
    tL2C_LCB *p_lcb;
    BT_HDR *p_pending;
    UINT8 packet_type;
    UINT16 pending_len;
    UINT8 *p_hcit_rcv_acl;
    UINT16 handle;


    p_data = (UINT8 *)p_buf + p_buf->offset;
    p_buf->layer_specific = 0;

    handle_info = (UINT16)(p_data[8] + (p_data[9] << 8));
    acl_len = (UINT16)(p_data[10] + (p_data[11] << 8));
    packet_type = (UINT8)((handle_info >> L2CAP_PKT_TYPE_SHIFT) &
                          L2CAP_PKT_TYPE_MASK);
    handle = handle_info & L2CAP_MASK_FLAG;
    l2cb.p_cur_hcit_lcb = NULL;

    p_lcb = l2cu_find_lcb_by_handle(handle);
    if (p_lcb == NULL)
        return p_buf;

    if (packet_type == L2CAP_PKT_START)
    {
        if (p_lcb->p_hcit_rcv_acl != NULL)
        {
            L2CAP_TRACE_WARNING0("L2CAP - dropping incomplete pkt");
            GKI_freebuf(p_lcb->p_hcit_rcv_acl);
        }

        p_lcb->p_hcit_rcv_acl = p_buf;
        l2cb.p_cur_hcit_lcb = p_lcb;
        p_pending = p_buf;
    }
    else
    {
        p_pending = p_lcb->p_hcit_rcv_acl;
        if (p_pending != NULL)
        {
            p_hcit_rcv_acl = (UINT8 *)(p_pending + 1) + p_pending->offset;
            pending_len = (UINT16)(p_hcit_rcv_acl[2] +
                                   (p_hcit_rcv_acl[3] << 8));

            if (pending_len + acl_len <= 0x69F)
            {
                l2cb.p_cur_hcit_lcb = p_lcb;
                if (p_buf->len > 4)
                {
                    memcpy((UINT8 *)(p_pending + 1) + p_pending->offset +
                               p_pending->len,
                           (UINT8 *)(p_buf + 1) + p_buf->offset + 4,
                           p_buf->len - 4);
                    p_pending->len += p_buf->len - 4;
                }

                GKI_freebuf(p_buf);
                pending_len += acl_len;
                p_hcit_rcv_acl[2] = (UINT8)pending_len;
                p_hcit_rcv_acl[3] = (UINT8)(pending_len >> 8);
            }
            else
            {
                L2CAP_TRACE_WARNING0("L2CAP - dropping too long pkt");
                GKI_freebuf(p_lcb->p_hcit_rcv_acl);
                p_lcb->p_hcit_rcv_acl = NULL;
                p_pending = NULL;
            }
        }
        else
        {
            p_pending = NULL;
        }
    }

    if (p_pending == NULL)
        GKI_freebuf(p_buf);

    return p_pending;
}

BOOLEAN l2cap_link_chk_pkt_end(void)
{
    tL2C_LCB *p_lcb;
    BT_HDR *p_buf;
    UINT8 *p_data;
    UINT16 packet_len;

    p_lcb = l2cb.p_cur_hcit_lcb;
    if (p_lcb == NULL || p_lcb->p_hcit_rcv_acl == NULL)
        return TRUE;

    p_buf = p_lcb->p_hcit_rcv_acl;
    p_data = (UINT8 *)p_buf + p_buf->offset;
    packet_len = (UINT16)(p_data[12] + (p_data[13] << 8));
    if (packet_len > p_buf->len - 8)
        return FALSE;

    p_lcb->p_hcit_rcv_acl = NULL;
    return TRUE;
}

void l2c_link_role_changed(BD_ADDR p_bd_addr, UINT8 role)
{
    tL2C_LCB *p_lcb;
    INT16 xx;

    p_lcb = l2cu_find_lcb_by_bd_addr(p_bd_addr);
    if (p_lcb != NULL)
        p_lcb->link_role = role;

    for (xx = 0, p_lcb = l2cb.lcb_pool; xx < MAX_L2CAP_LINKS;
         xx++, p_lcb++)
    {
        if (p_lcb->in_use && (p_lcb->link_state == LST_CONNECTING_WAIT_SWITCH))
            l2cu_create_conn_after_switch(p_lcb);
    }
}

void l2c_link_role_change_failed(void)
{
    tL2C_LCB *p_lcb;
    INT16 xx;

    for (xx = 0, p_lcb = l2cb.lcb_pool; xx < MAX_L2CAP_LINKS;
         xx++, p_lcb++)
    {
        if (p_lcb->in_use && (p_lcb->link_state == LST_CONNECTING_WAIT_SWITCH))
            l2cu_create_conn_after_switch(p_lcb);
    }
}

void l2c_link_segments_xmitted(BT_HDR *p_buf)
{
    UINT8 *p_data;
    UINT16 handle;
    tL2C_LCB *p_lcb;

    p_data = (UINT8 *)p_buf + p_buf->offset;
    handle = (UINT16)((p_data[8] + (p_data[9] << 8)) & L2CAP_MASK_FLAG);
    p_lcb = l2cu_find_lcb_by_handle(handle);

    if (p_lcb == NULL)
    {
        L2CAP_TRACE_WARNING1(
            "L2CAP - rcvd segment complete, unknown handle: %d", handle);
        GKI_freebuf(p_buf);
    }
    else if (p_lcb->link_state == LST_CONNECTED)
    {
        p_buf->layer_specific = 0;
        GKI_enqueue_head(&p_lcb->link_xmit_data_q, p_buf);
        p_lcb->partial_segment_being_sent = FALSE;
        l2c_link_check_send_pkts(p_lcb, NULL, NULL);
    }
    else
    {
        GKI_freebuf(p_buf);
    }
}

void l2c_pin_code_request(BD_ADDR p_bd_addr)
{
    tL2C_LCB *p_lcb;

    p_lcb = l2cu_find_lcb_by_bd_addr(p_bd_addr);
    if ((p_lcb != NULL) && (p_lcb->p_first_ccb == NULL))
        btu_start_timer(&p_lcb->timer_entry, BTU_TTYPE_L2CAP_LINK, 120);
}

/* gap_conn.c - GAP connections over L2CAP */

#include <types.h>
#include <string.h>

#include "revolution/BTE/stack/gap/gap_int.h"

/* Frames a warning */
static char gap_conn_banner[] = "*******";

void gap_connect_ind(BD_ADDR bd_addr, UINT16 lcid, UINT16 psm, UINT8 l2cap_id);
void gap_connect_cfm(UINT16 lcid, UINT16 result);
void gap_config_ind(UINT16 cid, tL2CAP_CFG_INFO *p_cfg);
void gap_config_cfm(UINT16 cid, tL2CAP_CFG_INFO *p_cfg);
void gap_disconnect_ind(UINT16 lcid, BOOLEAN ack_needed);
void gap_data_ind(UINT16 lcid, BT_HDR *p_buf);
void gap_congestion_ind(UINT16 lcid, BOOLEAN is_congested);

/*******************************************************************************
**
** Function         gap_find_conn_by_cid
**
** Description      Find the connection control block holding a CID.
**
*******************************************************************************/
static __inline tGAP_CONN_CB *gap_find_conn_by_cid(UINT16 cid)
{
    UINT8 xx = 0;
    tGAP_CONN_CB *p_ccb = &gap_cb.conn.ccb[0];

    while (xx < GAP_MAX_CONNECTIONS)
    {
        if ((p_ccb->state != GAP_CONN_STATE_IDLE)
         && (p_ccb->cid == cid))
        {
            return p_ccb;
        }
        xx++;
        p_ccb++;
    }

    return NULL;
}

/*******************************************************************************
**
** Function         gap_conn_init
**
** Description      Install the GAP connection handlers into the L2CAP
**                  registration block.
**
*******************************************************************************/
void gap_conn_init(void)
{
    gap_cb.conn.reg_info.pL2CA_ConnectInd_Cb       = gap_connect_ind;
    gap_cb.conn.reg_info.pL2CA_ConnectCfm_Cb       = gap_connect_cfm;
    gap_cb.conn.reg_info.pL2CA_ConnectPnd_Cb       = NULL;
    gap_cb.conn.reg_info.pL2CA_ConfigInd_Cb        = gap_config_ind;
    gap_cb.conn.reg_info.pL2CA_ConfigCfm_Cb        = gap_config_cfm;
    gap_cb.conn.reg_info.pL2CA_DisconnectInd_Cb    = gap_disconnect_ind;
    gap_cb.conn.reg_info.pL2CA_DisconnectCfm_Cb    = NULL;
    gap_cb.conn.reg_info.pL2CA_QoSViolationInd_Cb  = NULL;
    gap_cb.conn.reg_info.pL2CA_DataInd_Cb          = gap_data_ind;
    gap_cb.conn.reg_info.pL2CA_CongestionStatus_Cb = gap_congestion_ind;
}

/*******************************************************************************
**
** Function         gap_connect_ind
**
** Description      Handles an inbound connection indication from L2CAP.
**                  This is the case where we are acting as a server.
**
*******************************************************************************/
void gap_connect_ind(BD_ADDR bd_addr, UINT16 lcid, UINT16 psm, UINT8 l2cap_id)
{
    UINT16 xx;
    tGAP_CONN_CB *p_ccb = &gap_cb.conn.ccb[0];

    /* See if we have a connection block listening for this PSM */
    for (xx = 0; xx < GAP_MAX_CONNECTIONS; xx++, p_ccb++)
    {
        if ((p_ccb->state == GAP_CONN_STATE_LISTENING)
         && (p_ccb->psm == psm)
         && ((p_ccb->bd_addr_any == 0)
          || (memcmp(bd_addr, p_ccb->bd_addr, BD_ADDR_LEN) == 0)))
        {
            break;
        }
    }

    if (xx == GAP_MAX_CONNECTIONS)
    {
        GAP_TRACE_WARNING0(gap_conn_banner);
        GAP_TRACE_WARNING0("WARNING: GAP Conn Indication for Unexpected Bd Addr...Disconnecting");
        GAP_TRACE_WARNING0(gap_conn_banner);

        L2CA_DisconnectReq(lcid);
        return;
    }

    /* Found a listening block: accept the connection */
    p_ccb->state = GAP_CONN_STATE_CONFIGURING;
    memcpy(p_ccb->bd_addr, bd_addr, BD_ADDR_LEN);
    p_ccb->cid = lcid;

    L2CA_ConnectRsp(bd_addr, l2cap_id, lcid, 0, 0);

    GAP_TRACE_EVENT1("GAP_CONN - Rcvd L2CAP conn ind, CID: 0x%x", p_ccb->cid);

    L2CA_ConfigReq(lcid, &p_ccb->cfg);
}

/*******************************************************************************
**
** Function         gap_connect_cfm
**
** Description      Handles a connection confirm from L2CAP. This is the
**                  case where we are acting as a client.
**
*******************************************************************************/
void gap_connect_cfm(UINT16 lcid, UINT16 result)
{
    UINT8 xx;
    UINT16 psm;
    tGAP_CONN_CB *p_ccb;
    tGAP_CONN_CB *p_scan;
    BT_HDR *p_buf;

    /* Find the connection block for this CID */
    p_ccb = gap_find_conn_by_cid(lcid);
    if (p_ccb == NULL)
    {
        return;
    }

    if ((result == 0) && (p_ccb->state == GAP_CONN_STATE_CONNECTING))
    {
        /* Connection succeeded: start configuration */
        p_ccb->state = GAP_CONN_STATE_CONFIGURING;
        L2CA_ConfigReq(lcid, &p_ccb->cfg);
        return;
    }

    /* Connection failed */
    if (p_ccb->p_callback != NULL)
    {
        (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_CLOSED);
    }

    psm = p_ccb->psm;

    while (p_ccb->tx_queue.p_first != NULL)
    {
        GKI_freebuf(GKI_dequeue(&p_ccb->tx_queue));
    }

    p_ccb->state = GAP_CONN_STATE_IDLE;

    /* If no other connection is registered for the PSM, deregister it */
    xx = 0;
    p_scan = &gap_cb.conn.ccb[0];
    while (xx < GAP_MAX_CONNECTIONS)
    {
        if ((p_scan->state != GAP_CONN_STATE_IDLE)
         && (p_scan->psm == psm))
        {
            return;
        }
        xx++;
        p_scan++;
    }

    L2CA_Deregister(psm);
}

/*******************************************************************************
**
** Function         gap_config_ind
**
** Description      Handles a configuration indication from L2CAP.
**
*******************************************************************************/
void gap_config_ind(UINT16 cid, tL2CAP_CFG_INFO *p_cfg)
{
    tGAP_CONN_CB *p_ccb;

    p_ccb = gap_find_conn_by_cid(cid);
    if (p_ccb == NULL)
    {
        return;
    }

    if (!p_cfg->mtu_present || (p_cfg->mtu > GAP_DATA_MAX_MTU_SIZE))
    {
        p_ccb->rem_mtu_size = GAP_DATA_MAX_MTU_SIZE;
    }
    else
    {
        p_ccb->rem_mtu_size = p_cfg->mtu;
    }

    /* We do not request any other configuration options */
    p_cfg->flush_to_present = FALSE;
    p_cfg->mtu_present      = FALSE;
    p_cfg->result           = 0;

    L2CA_ConfigRsp(cid, p_cfg);

    p_ccb->cfg_flags |= GAP_CFG_FLAGS_CFG_DONE_IND;

    if (p_ccb->cfg_flags & GAP_CFG_FLAGS_CFG_DONE_CFM)
    {
        p_ccb->state = GAP_CONN_STATE_CONNECTED;
        (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_OPENED);
    }
}

/*******************************************************************************
**
** Function         gap_config_cfm
**
** Description      Handles a configuration confirm from L2CAP.
**
*******************************************************************************/
void gap_config_cfm(UINT16 cid, tL2CAP_CFG_INFO *p_cfg)
{
    UINT8 xx;
    UINT16 psm;
    tGAP_CONN_CB *p_ccb;
    tGAP_CONN_CB *p_scan;
    BT_HDR *p_buf;

    p_ccb = gap_find_conn_by_cid(cid);
    if (p_ccb == NULL)
    {
        return;
    }

    if (p_cfg->result == 0)
    {
        p_ccb->cfg_flags |= GAP_CFG_FLAGS_CFG_DONE_CFM;

        if (p_ccb->cfg_flags & GAP_CFG_FLAGS_CFG_DONE_IND)
        {
            p_ccb->state = GAP_CONN_STATE_CONNECTED;
            (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_OPENED);
        }
        return;
    }

    /* Configuration failed: tear the connection down */
    (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_CLOSED);

    psm = p_ccb->psm;

    while (p_ccb->tx_queue.p_first != NULL)
    {
        GKI_freebuf(GKI_dequeue(&p_ccb->tx_queue));
    }

    p_ccb->state = GAP_CONN_STATE_IDLE;

    xx = 0;
    p_scan = &gap_cb.conn.ccb[0];
    while (xx < GAP_MAX_CONNECTIONS)
    {
        if ((p_scan->state != GAP_CONN_STATE_IDLE)
         && (p_scan->psm == psm))
        {
            return;
        }
        xx++;
        p_scan++;
    }

    L2CA_Deregister(psm);
}

/*******************************************************************************
**
** Function         gap_disconnect_ind
**
** Description      Handles a disconnect indication from L2CAP.
**
*******************************************************************************/
void gap_disconnect_ind(UINT16 lcid, BOOLEAN ack_needed)
{
    UINT8 xx;
    UINT16 psm;
    tGAP_CONN_CB *p_ccb;
    tGAP_CONN_CB *p_scan;
    BT_HDR *p_buf;

    GAP_TRACE_EVENT1("GAP_CONN - Rcvd L2CAP disc, CID: 0x%x", lcid);

    p_ccb = gap_find_conn_by_cid(lcid);
    if (p_ccb == NULL)
    {
        return;
    }

    if (ack_needed)
    {
        L2CA_DisconnectRsp(lcid);
    }

    (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_CLOSED);

    psm = p_ccb->psm;

    while (p_ccb->tx_queue.p_first != NULL)
    {
        GKI_freebuf(GKI_dequeue(&p_ccb->tx_queue));
    }

    p_ccb->state = GAP_CONN_STATE_IDLE;

    xx = 0;
    p_scan = &gap_cb.conn.ccb[0];
    while (xx < GAP_MAX_CONNECTIONS)
    {
        if ((p_scan->state != GAP_CONN_STATE_IDLE)
         && (p_scan->psm == psm))
        {
            return;
        }
        xx++;
        p_scan++;
    }

    L2CA_Deregister(psm);
}

/*******************************************************************************
**
** Function         gap_data_ind
**
** Description      Handles incoming data from L2CAP.
**
*******************************************************************************/
void gap_data_ind(UINT16 lcid, BT_HDR *p_buf)
{
    tGAP_CONN_CB *p_ccb;

    p_ccb = gap_find_conn_by_cid(lcid);
    if (p_ccb == NULL)
    {
        GKI_freebuf(p_buf);
        return;
    }

    if (p_ccb->state == GAP_CONN_STATE_CONNECTED)
    {
        GKI_enqueue(&p_ccb->tx_queue, p_buf);
        (*p_ccb->p_callback)(p_ccb->handle, GAP_EVT_CONN_DATA_AVAIL);
    }
    else
    {
        GKI_freebuf(p_buf);
    }
}

/*******************************************************************************
**
** Function         gap_congestion_ind
**
** Description      Handles a congestion status change from L2CAP.
**
*******************************************************************************/
void gap_congestion_ind(UINT16 lcid, BOOLEAN is_congested)
{
    tGAP_CONN_CB *p_ccb;

    GAP_TRACE_EVENT2("GAP_CONN - Rcvd L2CAP Is Congested (%d), CID: 0x%x", is_congested, lcid);

    p_ccb = gap_find_conn_by_cid(lcid);
    if (p_ccb == NULL)
    {
        return;
    }

    (*p_ccb->p_callback)(p_ccb->handle,
                         (is_congested) ? GAP_EVT_CONN_CONGESTED : GAP_EVT_CONN_UNCONGESTED);
}
